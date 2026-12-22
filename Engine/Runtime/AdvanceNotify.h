///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AdvanceNotify.h
/// Description  :  Engine advance notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::Engine
{
	///----------------------------------------------------------------------------------------------------
	/// IAdvanceNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IAdvanceNotifyHandler : public Engine::INotifyHandler<IAdvanceNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnAdvanceNotify:
		/// 	Called once per frame on the render thread, before the frame is rendered.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAdvanceNotify() = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IAdvanceNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IAdvanceNotifier : public Engine::INotifier<IAdvanceNotifyHandler>
	{
		protected:
		void NotifyAdvance()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("Advance/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAdvanceNotify();
			}
		}
	};
}
