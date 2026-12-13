///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UpdNotify.h
/// Description  :  Nexus self-update notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// IUpdateNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IUpdateNotifyHandler : public Engine::INotifyHandler<IUpdateNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnSelfUpdated:
		/// 	Called on a Clockwork task, after an update was installed for the next start.
		///----------------------------------------------------------------------------------------------------
		virtual void OnSelfUpdated() = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IUpdateNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IUpdateNotifier : public Engine::INotifier<IUpdateNotifyHandler>
	{
		protected:
		void NotifySelfUpdated()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("SelfUpdated/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnSelfUpdated();
			}
		}
	};
}
