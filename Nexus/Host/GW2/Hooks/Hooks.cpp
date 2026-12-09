///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Hooks.cpp
/// Description  :  Implementation for hooked/detoured functions.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Hooks.h"

#include <cstdint>
#include <d3d11.h>
#include <d3dcommon.h>
#include <dxgi.h>
#include <dxgi1_2.h>
#include <dxgi1_4.h>
#include <dxgiformat.h>
#include <mutex>
#include <windows.h>

#include "Services/Hooking/minhook/mh_hook.h"

#include "Host/GW2/GW2Runtime.h"
#include "Engine/Runtime/Runtime.h"
#include "Engine/Inputs/RawInput/RiApi.h"
#include "Core/Logging/LogApi.h"
#include "Host/GW2/Inputs/GameBinds/GbApi.h"
#include "Host/GW2/Inputs/MouseResetFix.h"
#include "HkGameWindow.h"
#include "Engine/Graphics/Renderer/RdrNotify.h"
#include "Engine/Runtime/AdvanceNotify.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "UI/UiContext.h"

namespace Raidcore::GW2::Hooks
{
	///----------------------------------------------------------------------------------------------------
	/// CRenderNotifier Class
	/// 	Source of the present and resize notifications raised by the swap chain detours.
	///----------------------------------------------------------------------------------------------------
	class CRenderNotifier : public Engine::Graphics::IRenderNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// SwapChain:
		/// 	Notifies a new swap chain. Separate from the present notification, so components created on it
		/// 	see the same frame.
		///----------------------------------------------------------------------------------------------------
		void SwapChain(IDXGISwapChain* aSwapChain)
		{
			if (aSwapChain != this->CurrentSwapChain)
			{
				this->CurrentSwapChain = aSwapChain;
				this->NotifySwapChain();
			}
		}

		void Present()
		{
			this->NotifyPresent();
		}

		void Resize(uint32_t aWidth, uint32_t aHeight)
		{
			this->NotifyResize(aWidth, aHeight);
		}

		private:
		IDXGISwapChain* CurrentSwapChain = nullptr;
	};

	static CRenderNotifier s_RenderNotifier;

	///----------------------------------------------------------------------------------------------------
	/// CAdvanceNotifier Class
	/// 	Source of the engine advance, raised once per frame by the present detour.
	///----------------------------------------------------------------------------------------------------
	class CAdvanceNotifier : public Engine::IAdvanceNotifier
	{
		public:
		void Advance()
		{
			this->NotifyAdvance();
		}
	};

	static CAdvanceNotifier s_AdvanceNotifier;

	/* Other swap chains may present on other threads: one frame's advance and present must not interleave with another's. */
	static std::recursive_mutex s_FrameMutex;

	///----------------------------------------------------------------------------------------------------
	/// CWndProcNotifier Class
	/// 	Source of the window message notification raised by the window procedure detour.
	///----------------------------------------------------------------------------------------------------
	class CWndProcNotifier : public Engine::Input::IWndProcNotifier
	{
		public:
		UINT WndProc(HWND& hWnd, UINT& uMsg, WPARAM& wParam, LPARAM& lParam)
		{
			return this->NotifyWndProc(hWnd, uMsg, wParam, lParam);
		}
	};

	static CWndProcNotifier s_WndProcNotifier;

	inline PBYTE FollowJmpChain(PBYTE aPointer)
	{
		while (true)
		{
			if (aPointer[0] == 0xE9)
			{
				/* near jmp */
				/* address is relative to after jmp */
				aPointer += 5 + *(__unaligned signed int*) & aPointer[1]; // jmp +imm32
			}
			else if (aPointer[0] == 0xFF && aPointer[1] == 0x25)
			{
				/* far jmp */
				/* x64: address is relative to after jmp */
				/* x86: absolute address can be read directly */
#ifdef _WIN64
				aPointer += 6 + *(__unaligned signed int*) & aPointer[2]; // jmp [+imm32]
#else
				aPointer = *(__unaligned signed int*) & aPointer[2]; // jmp [imm32]
#endif
				/* dereference to get the actual target address */
				aPointer = *(__unaligned PBYTE*)aPointer;
			}
			else
			{
				break;
			}
		}

		return aPointer;
	}

	void HookIDXGISwapChain()
	{
		if (Hooks::Target::DXGIPresent && Hooks::Target::DXGIResizeBuffers) { return; }

		/* Create and register window class for temp window. */
		WNDCLASSEXA wc{};
		wc.cbSize = sizeof(wc);
		wc.lpfnWndProc = DefWindowProcA;
		wc.hInstance = GetModuleHandleA(0);
		wc.hbrBackground = (HBRUSH)(COLOR_WINDOW);
		wc.lpszClassName = "Raidcore_Dx_Window_Class";
		RegisterClassExA(&wc);

		/* Create the temp window. */
		HWND wnd = CreateWindowExA(0, wc.lpszClassName, 0, WS_OVERLAPPED, 0, 0, 1280, 720, 0, 0, wc.hInstance, 0);

		/* If window creation failed, deregister the class and log an error. */
		if (!wnd)
		{
			UnregisterClassA(wc.lpszClassName, wc.hInstance);

			Core::LogCritical(Engine::CH_CORE, "Failed creating temporary window.");
			return;
		}

		/* Create description for our temp swapchain. */
		DXGI_SWAP_CHAIN_DESC swapChainDesc{};
		swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = 1;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.OutputWindow = wnd;
		swapChainDesc.Windowed = TRUE;

		/* Temporary interface pointers used to hook. */
		ID3D11Device*        device  = nullptr;
		ID3D11DeviceContext* context = nullptr;
		IDXGISwapChain*      swap    = nullptr;

		/* Create the swapchain. */
		if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, 0, 0, 0, D3D11_SDK_VERSION, &swapChainDesc, &swap, &device, 0, &context)))
		{
			IDXGISwapChain1* swap1 = nullptr;
			IDXGISwapChain3* swap3 = nullptr;

			swap->QueryInterface(IID_PPV_ARGS(&swap1));
			swap->QueryInterface(IID_PPV_ARGS(&swap3));

			LPVOID* vtbl = *(LPVOID**)swap;
			LPVOID* vtbl1 = swap1 ? *reinterpret_cast<LPVOID**>(swap1) : nullptr;
			LPVOID* vtbl3 = swap3 ? *reinterpret_cast<LPVOID**>(swap3) : nullptr;

			Core::LogDebug(Engine::CH_CORE, "HOOK BEGIN");

			/* Create and enable VT hooks. */
			/* Follow the jump chain to work nicely with various other hooks. */

			if (vtbl)
			{
				MH_CreateHook(FollowJmpChain((PBYTE)vtbl[8]), (LPVOID)&Detour::DXGIPresent, (LPVOID*)&Target::DXGIPresent);
				MH_CreateHook(FollowJmpChain((PBYTE)vtbl[13]), (LPVOID)&Detour::DXGIResizeBuffers, (LPVOID*)&Target::DXGIResizeBuffers);
			}

			/*if (vtbl1)
			{
				MH_CreateHook(FollowJmpChain((PBYTE)vtbl1[22]), (LPVOID)&Detour::DXGIPresent1, (LPVOID*)&Target::DXGIPresent1);
				swap1->Release();
			}*/

			/*if (vtbl3)
			{
				MH_CreateHook(FollowJmpChain((PBYTE)vtbl3[26]), (LPVOID)&Detour::DXGIResizeBuffers1, (LPVOID*)&Target::DXGIResizeBuffers1);
				swap3->Release();
			}*/

			MH_EnableHook(MH_ALL_HOOKS);

			Core::LogDebug(Engine::CH_CORE, "HOOK END");

			/* Release the temporary interfaces. */
			context->Release();
			device->Release();
			swap->Release();
		}
		else
		{
			Core::LogCritical(Engine::CH_CORE, "Failed to create D3D11 device and swapchain.");
		}

		/* Destroy the temporary window. */
		DestroyWindow(wnd);
	}

	namespace Target
	{
		WNDPROC          WndProc            = nullptr;
		DXPRESENT        DXGIPresent        = nullptr;
		DXRESIZEBUFFERS  DXGIResizeBuffers  = nullptr;
	}

	namespace Detour
	{
		LRESULT __stdcall WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
		{
			static GW2::CRuntime* s_Runtime = GW2::CRuntime::Get();

			/* Created here, so they are subscribed before the first message is notified. */
			static Engine::Input::CRawInputApi*   s_RawInputApi   = s_Runtime->GetRawInputApi();
			static GW2::CGameBindsApi*  s_GameBindsApi  = s_Runtime->GetGameBindsApi();
			static GW2::CMouseResetFix* s_MouseResetFix = s_Runtime->GetMouseResetFix();

			if (s_WndProcNotifier.WndProc(hWnd, uMsg, wParam, lParam) == NOTIFY_CONSUMED) { return 0; }

			return CallWindowProcA(Target::WndProc, hWnd, uMsg, wParam, lParam);
		}

		HRESULT __stdcall DXGIPresent(IDXGISwapChain* pChain, UINT SyncInterval, UINT Flags)
		{
			static GW2::CRuntime* s_Runtime = GW2::CRuntime::Get();

			/* Created here, so they are subscribed before the first present is notified. The event router
			 * and the Mumble reader (it shares the Mumble and NexusLink resources) come before the game
			 * window, which creates the UI through its window notification and then starts loading addons. */
			static GW2::CEventRouter* s_EventRouter = s_Runtime->GetEventRouter();
			static GW2::CMumbleReader* s_MumbleReader = s_Runtime->GetMumbleReader();
			static CGameWindow* s_GameWindow = s_Runtime->GetGameWindow();
			static Engine::Graphics::CTextureLoader* s_TextureLoader = s_Runtime->GetTextureService();
			static Engine::Graphics::RenderContext_t* s_RenderContext = s_Runtime->GetRendererCtx();

			s_RenderContext->SwapChain = pChain;

			{
				const std::lock_guard<std::recursive_mutex> lock(s_FrameMutex);
				s_RenderNotifier.SwapChain(pChain);
				s_AdvanceNotifier.Advance();
				s_RenderNotifier.Present();
			}

			return Target::DXGIPresent(pChain, SyncInterval, Flags);
		}

		HRESULT __stdcall DXGIResizeBuffers(IDXGISwapChain* pChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
		{
			/* The game may resize before its first present. */
			static CGameWindow* s_GameWindow = GW2::CRuntime::Get()->GetGameWindow();

			{
				const std::lock_guard<std::recursive_mutex> lock(s_FrameMutex);
				s_RenderNotifier.Resize(Width, Height);
			}

			return Target::DXGIResizeBuffers(pChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
		}
	}
}
