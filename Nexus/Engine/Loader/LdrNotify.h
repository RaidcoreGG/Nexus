///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LdrNotify.h
/// Description  :  Notifications of addons the loader creates and destroys.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Engine/Notifier/Notifier.h"
#include "LdrAddonBase.h"

namespace Raidcore::Engine
{
	/* Holders of addons across frames drop them before the UI waits for the frame in progress. */
	constexpr int32_t LOADER_PRIO_ADDONS_PAGE = 0;
	constexpr int32_t LOADER_PRIO_UI          = 100;

	///----------------------------------------------------------------------------------------------------
	/// ILoaderNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class ILoaderNotifyHandler : public Engine::INotifyHandler<ILoaderNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnAddonCreated:
		/// 	Called on the scan thread once a new addon is tracked, before the loader queues its load.
		/// 	Its interfaces may not be known yet.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonCreated(IAddon* aAddon) {}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonDestroying:
		/// 	Called on the thread removing the addon, right before it is deleted. It is no longer tracked,
		/// 	so GetAddons and GetOwner no longer return it. Drop every pointer to it before returning.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonDestroying(IAddon* aAddon) {}
	};

	///----------------------------------------------------------------------------------------------------
	/// ILoaderNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class ILoaderNotifier : public Engine::INotifier<ILoaderNotifyHandler>
	{
		protected:
		void NotifyAddonCreated(IAddon* aAddon)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonCreated/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonCreated(aAddon);
			}
		}

		void NotifyAddonDestroying(IAddon* aAddon)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonDestroying/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonDestroying(aAddon);
			}
		}
	};
}
