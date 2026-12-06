///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HkGameWindow.cpp
/// Description  :  Tracks the game's swap chain and window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "HkGameWindow.h"

#include <cassert>

#include "Host/GW2/Addons/API/NexusLink.h"
#include "Host/GW2/Main.h"
#include "HkConst.h"
#include "Hooks.h"

namespace Raidcore::GW2::Hooks
{
	CGameWindow::CGameWindow(Engine::Graphics::RenderContext_t* aRenderContext, Engine::CLoader* aLoader, Engine::CDataLinkApi* aDataLink, Engine::CEventApi* aEventApi)
	{
		assert(aRenderContext);
		assert(aLoader);
		assert(aDataLink);
		assert(aEventApi);

		this->RenderContext = aRenderContext;
		this->Loader        = aLoader;
		this->DataLink      = aDataLink;
		this->EventApi      = aEventApi;

		this->INotifyHandler<Engine::Graphics::IPresentNotifyHandler>::Attach(Engine::Graphics::PRESENT_PRIO_WINDOW);
		this->INotifyHandler<Engine::Graphics::IResizeNotifyHandler>::Attach(Engine::Graphics::RESIZE_PRIO_WINDOW);
		this->INotifyHandler<Engine::Input::IWndProcNotifyHandler>::Attach(Engine::Input::WNDPROC_PRIO_SHUTDOWN);
	}

	CGameWindow::~CGameWindow()
	{
		this->INotifyHandler<Engine::Input::IWndProcNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Graphics::IResizeNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Graphics::IPresentNotifyHandler>::Detach();
	}

	void CGameWindow::OnPresentNotify()
	{
		this->RenderContext->Metrics.FrameCount++;

		/* The swap chain used to hook is not the one the game created. */
		if (this->SwapChain != this->RenderContext->SwapChain)
		{
			this->SwapChain = this->RenderContext->SwapChain;

			DXGI_SWAP_CHAIN_DESC swapChainDesc{};
			this->SwapChain->GetDesc(&swapChainDesc);

			this->RenderContext->Window.Handle = swapChainDesc.OutputWindow;

			/* The game may never resize after creating its swap chain (e.g. under Wine), so the size has to be known now. */
			this->SetSize(swapChainDesc.BufferDesc.Width, swapChainDesc.BufferDesc.Height);

			Hooks::Target::WndProc = (WNDPROC)SetWindowLongPtr(this->RenderContext->Window.Handle, GWLP_WNDPROC, (LONG_PTR)Hooks::Detour::WndProc);

			this->Loader->InitDirectoryUpdates();
		}
	}

	void CGameWindow::OnResizeNotify(uint32_t aWidth, uint32_t aHeight)
	{
		this->SetSize(aWidth, aHeight);
	}

	void CGameWindow::SetSize(UINT aWidth, UINT aHeight)
	{
		this->RenderContext->Window.Width  = aWidth;
		this->RenderContext->Window.Height = aHeight;

		NexusLinkData_t* nexuslink = (NexusLinkData_t*)this->DataLink->GetResource(DL_NEXUS_LINK);

		/* Written now, as addons read it on the resize event before the next frame updates it. */
		if (nexuslink)
		{
			nexuslink->Width  = aWidth;
			nexuslink->Height = aHeight;
		}

		this->EventApi->Raise(EV_WINDOW_RESIZED);
	}

	UINT CGameWindow::OnWndProcNotify(HWND& hWnd, UINT& uMsg, WPARAM& wParam, LPARAM& lParam)
	{
		if (uMsg == WM_DESTROY)
		{
			GW2::Shutdown(uMsg);
		}

		return 1;
	}
}
