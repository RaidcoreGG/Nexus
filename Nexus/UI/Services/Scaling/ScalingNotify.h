///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ScalingNotify.h
/// Description  :  UI scaling notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// IScalingUpdateNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IScalingUpdateNotifyHandler : public Engine::INotifyHandler<IScalingUpdateNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnScalingUpdateNotify:
		/// 	Called when the DPI or the minimum resolution scaling changed, with their product. Synchronous
		/// 	within the resize notification, so it lands before the game window raises EV_WINDOW_RESIZED.
		///----------------------------------------------------------------------------------------------------
		virtual void OnScalingUpdateNotify(float aScale) = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IScalingUpdateNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IScalingUpdateNotifier : public Engine::INotifier<IScalingUpdateNotifyHandler>
	{
		protected:
		void NotifyScalingUpdate(float aScale)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("ScalingUpdate/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnScalingUpdateNotify(aScale);
			}
		}
	};
}
