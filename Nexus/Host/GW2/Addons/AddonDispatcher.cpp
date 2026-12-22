///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonDispatcher.cpp
/// Description  :  Holds the addon actions until everything the addon api needs exists.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "AddonDispatcher.h"

#include <cassert>

#include "Engine/Graphics/Textures/TxLoader.h"
#include "Host/GW2/Hooks/HkGameWindow.h"
#include "Services/Async/Clockwork/Clockwork.h"
#include "UI/UiContext.h"

namespace Raidcore::GW2
{
	CAddonDispatcher::CAddonDispatcher(Engine::Graphics::RenderContext_t* aRenderContext, const UI::CUiContext* aUiContext) : Core::ILogChannel("AddonDispatcher")
	{
		assert(aRenderContext);
		assert(aUiContext);

		this->RenderContext = aRenderContext;
		this->UiContext     = aUiContext;

		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Attach<Engine::NotifyAfter<UI::CUiContext>, Engine::NotifyBefore<Engine::Graphics::CTextureLoader>>();
		this->INotifyHandler<Engine::Graphics::IRenderNotifyHandler>::Attach<Engine::NotifyAfter<Hooks::CGameWindow, UI::CUiContext>>();
	}

	CAddonDispatcher::~CAddonDispatcher()
	{
		this->INotifyHandler<Engine::Graphics::IRenderNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Graphics::IWindowNotifyHandler>::Detach();
	}

	void CAddonDispatcher::Dispatch(std::function<void()> aTask)
	{
		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			if (!this->IsReady)
			{
				this->Parked.push_back(std::move(aTask));
				return;
			}
		}

		Clockwork::Run<void>(Clockwork::ETaskPriority::Normal, [task = std::move(aTask)](Clockwork::CancellationToken aToken)
		{
			task();
		});
	}

	void CAddonDispatcher::OnWindowNotify()
	{
		this->TryReady();
	}

	void CAddonDispatcher::OnSwapChainNotify()
	{
		this->TryReady();
	}

	void CAddonDispatcher::TryReady()
	{
		std::vector<std::function<void()>> parked;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			if (this->IsReady) { return; }

			if (!this->RenderContext->Window.Handle) { return; }
			if (!this->RenderContext->SwapChain)     { return; }
			if (!this->RenderContext->Device)        { return; }
			if (!this->RenderContext->DeviceContext) { return; }

			if (!this->UiContext->IsBackendInitialized()) { return; }

			this->IsReady = true;
			parked.swap(this->Parked);
		}

		this->LogDebug("Ready. Dispatching %zu parked addon queues.", parked.size());

		for (std::function<void()>& task : parked)
		{
			Clockwork::Run<void>(Clockwork::ETaskPriority::Normal, [task = std::move(task)](Clockwork::CancellationToken aToken)
			{
				task();
			});
		}
	}
}
