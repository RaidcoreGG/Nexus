///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HkGameWindow.h
/// Description  :  Tracks the game's swap chain and window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <dxgi.h>
#include <windows.h>

#include "Engine/DataLink/DlApi.h"
#include "Engine/Events/EvtApi.h"
#include "Engine/Inputs/RawInput/WndProcNotify.h"
#include "Engine/Loader/Loader.h"
#include "Engine/Graphics/Renderer/RdrNotify.h"
#include "Engine/Graphics/Renderer/RdrContext.h"

namespace Raidcore::GW2::Hooks
{
	///----------------------------------------------------------------------------------------------------
	/// CGameWindow Class
	///----------------------------------------------------------------------------------------------------
	class CGameWindow : public Engine::Graphics::IPresentNotifyHandler, public Engine::Graphics::IResizeNotifyHandler, public Engine::Input::IWndProcNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CGameWindow(Engine::Graphics::RenderContext_t* aRenderContext, Engine::CLoader* aLoader, Engine::CDataLinkApi* aDataLink, Engine::CEventApi* aEventApi);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CGameWindow();

		///----------------------------------------------------------------------------------------------------
		/// OnPresentNotify:
		/// 	Counts the frame and takes over the window procedure once the game's swap chain is known.
		///----------------------------------------------------------------------------------------------------
		void OnPresentNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// OnResizeNotify:
		/// 	Stores the new window size and raises EV_WINDOW_RESIZED.
		///----------------------------------------------------------------------------------------------------
		void OnResizeNotify(uint32_t aWidth, uint32_t aHeight) override;

		///----------------------------------------------------------------------------------------------------
		/// OnWndProcNotify:
		/// 	Shuts down on WM_DESTROY. Never consumes.
		///----------------------------------------------------------------------------------------------------
		UINT OnWndProcNotify(HWND& hWnd, UINT& uMsg, WPARAM& wParam, LPARAM& lParam) override;

		private:
		Engine::Graphics::RenderContext_t* RenderContext;
		Engine::CLoader*                   Loader;
		Engine::CDataLinkApi*              DataLink;
		Engine::CEventApi*                 EventApi;
		IDXGISwapChain*                    SwapChain     = nullptr;

		///----------------------------------------------------------------------------------------------------
		/// SetSize:
		/// 	Stores the window size on the render context and the NexusLink, then raises EV_WINDOW_RESIZED.
		///----------------------------------------------------------------------------------------------------
		void SetSize(UINT aWidth, UINT aHeight);
	};
}
