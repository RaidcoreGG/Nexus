///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LibNotify.h
/// Description  :  Addon library update notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// ILibraryUpdateNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class ILibraryUpdateNotifyHandler : public Engine::INotifyHandler<ILibraryUpdateNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnLibraryUpdateNotify:
		/// 	Called on a Clockwork task, after the library addons and categories were fetched.
		///----------------------------------------------------------------------------------------------------
		virtual void OnLibraryUpdateNotify() = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// ILibraryUpdateNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class ILibraryUpdateNotifier : public Engine::INotifier<ILibraryUpdateNotifyHandler>
	{
		protected:
		void NotifyLibraryUpdate()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("LibraryUpdate/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnLibraryUpdateNotify();
			}
		}
	};
}
