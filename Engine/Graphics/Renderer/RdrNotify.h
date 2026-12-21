///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RdrNotify.h
/// Description  :  Frame present and resize notifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::Engine::Graphics
{
	constexpr int32_t RENDER_PRIO_SCALING  = 0;
	constexpr int32_t RENDER_PRIO_WINDOW   = 100;
	constexpr int32_t RENDER_PRIO_UI       = 300;
	constexpr int32_t RENDER_PRIO_ADDONS   = 400;

	///----------------------------------------------------------------------------------------------------
	/// IRenderNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IRenderNotifyHandler : public Engine::INotifyHandler<IRenderNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnPresentNotify:
		/// 	Called every frame, before the game presents it.
		///----------------------------------------------------------------------------------------------------
		virtual void OnPresentNotify() {}

		///----------------------------------------------------------------------------------------------------
		/// OnSwapChainNotify:
		/// 	Called before OnPresentNotify when another swap chain presents than before (the first present).
		/// 	The swap chain is on the render context.
		///----------------------------------------------------------------------------------------------------
		virtual void OnSwapChainNotify() {}

		///----------------------------------------------------------------------------------------------------
		/// OnResizeNotify:
		/// 	Called before the back buffers are resized.
		///----------------------------------------------------------------------------------------------------
		virtual void OnResizeNotify(uint32_t aWidth, uint32_t aHeight) {}
	};

	///----------------------------------------------------------------------------------------------------
	/// IRenderNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IRenderNotifier : public Engine::INotifier<IRenderNotifyHandler>
	{
		protected:
		void NotifyPresent()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("Present/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnPresentNotify();
			}
		}

		void NotifySwapChain()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("SwapChain/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnSwapChainNotify();
			}
		}

		void NotifyResize(uint32_t aWidth, uint32_t aHeight)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("Resize/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnResizeNotify(aWidth, aHeight);
			}
		}
	};
}
