///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonDispatcher.h
/// Description  :  Holds the addon actions until everything the addon api needs exists.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <functional>
#include <mutex>
#include <vector>

#include "Core/Logging/LogChannel.h"
#include "Engine/Graphics/Renderer/RdrContext.h"
#include "Engine/Graphics/Renderer/RdrNotify.h"
#include "Engine/Graphics/Renderer/RdrWindowNotify.h"

namespace Raidcore::UI
{
	class CUiContext;
}

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// CAddonDispatcher Class
	/// 	Parks the addon action queues until the window, the swap chain, the device and the UI exist,
	/// 	so no addon api is built without them. Parked queues occupy no worker.
	///----------------------------------------------------------------------------------------------------
	class CAddonDispatcher : public Core::ILogChannel
		, public Engine::Graphics::IWindowNotifyHandler
		, public Engine::Graphics::IRenderNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CAddonDispatcher(Engine::Graphics::RenderContext_t* aRenderContext, const UI::CUiContext* aUiContext);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CAddonDispatcher();

		///----------------------------------------------------------------------------------------------------
		/// Dispatch:
		/// 	Runs the task on Clockwork if ready, otherwise parks it until then.
		///----------------------------------------------------------------------------------------------------
		void Dispatch(std::function<void()> aTask);

		///----------------------------------------------------------------------------------------------------
		/// OnWindowNotify:
		/// 	Checks whether everything is ready, after the UI was created.
		///----------------------------------------------------------------------------------------------------
		void OnWindowNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// OnSwapChainNotify:
		/// 	Checks whether everything is ready.
		///----------------------------------------------------------------------------------------------------
		void OnSwapChainNotify() override;

		private:
		Engine::Graphics::RenderContext_t* RenderContext;
		const UI::CUiContext*              UiContext;

		std::mutex                         Mutex;
		bool                               IsReady = false;
		std::vector<std::function<void()>> Parked;

		///----------------------------------------------------------------------------------------------------
		/// TryReady:
		/// 	Becomes ready once every condition is met and dispatches the parked tasks. Stays ready.
		///----------------------------------------------------------------------------------------------------
		void TryReady();
	};
}
