///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AlertNotify.h
/// Description  :  Alert notification, for components that alert without knowing who shows the alert.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <utility>

#include "Engine/Notifier/Notifier.h"
#include "UI/Services/Alerts/AlMessage.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// IAlertNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IAlertNotifyHandler : public Engine::INotifyHandler<IAlertNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnAlertNotify:
		/// 	A component raised an alert. Any thread.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAlertNotify(const AlertMessage_t& aAlert) = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IAlertNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IAlertNotifier : public Engine::INotifier<IAlertNotifyHandler>
	{
		protected:
		///----------------------------------------------------------------------------------------------------
		/// NotifyAlert:
		/// 	Raises an alert joined from strings and display strings.
		///----------------------------------------------------------------------------------------------------
		template<typename... Args>
		void NotifyAlert(EAlertType aType, Args&&... aParts)
		{
			AlertMessage_t alert{ aType };
			(alert.Parts.emplace_back(AlertPart_t(std::forward<Args>(aParts))), ...);

			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("Alert/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAlertNotify(alert);
			}
		}
	};
}
