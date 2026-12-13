///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RdrWindowNotify.h
/// Description  :  Notification that the game window and its device are known.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::Engine::Graphics
{
	constexpr int32_t WINDOW_PRIO_SCALING  = 0;
	constexpr int32_t WINDOW_PRIO_UI       = 100;
	constexpr int32_t WINDOW_PRIO_ADDONS   = 200;
	constexpr int32_t WINDOW_PRIO_TEXTURES = 300;

	///----------------------------------------------------------------------------------------------------
	/// IWindowNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IWindowNotifyHandler : public Engine::INotifyHandler<IWindowNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnWindowNotify:
		/// 	Called on the render thread when the window handle changed. The handle, the window size,
		/// 	the swap chain and the device are on the render context.
		///----------------------------------------------------------------------------------------------------
		virtual void OnWindowNotify() = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IWindowNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IWindowNotifier : public Engine::INotifier<IWindowNotifyHandler>
	{
		protected:
		void NotifyWindow()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("Window/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnWindowNotify();
			}
		}
	};
}
