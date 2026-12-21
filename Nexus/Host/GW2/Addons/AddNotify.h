///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddNotify.h
/// Description  :  Addon state notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>

#include "AddEnum.h"
#include "Engine/Notifier/Notifier.h"

namespace Raidcore::GW2
{
	constexpr int32_t ADDONSTATE_PRIO_MAINWINDOW   = 0;
	constexpr int32_t ADDONSTATE_PRIO_ADDONSWINDOW = 100;
	constexpr int32_t ADDONSTATE_PRIO_QUICKACCESS  = 200;
	constexpr int32_t ADDONSTATE_PRIO_ALERTS       = 300;

	///----------------------------------------------------------------------------------------------------
	/// EAddonStateNotify Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EAddonStateNotify
	{
		Inspected, /* The interfaces were read: after the addon was created, or its file changed while unloaded. */
		Loaded,
		Unloaded,
		VolatileDisabled /* The load was canceled, the game was updated since the addon last loaded. */
	};

	///----------------------------------------------------------------------------------------------------
	/// IAddonStateNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IAddonStateNotifyHandler : public Engine::INotifyHandler<IAddonStateNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnAddonStateNotify:
		/// 	Called on the addon's thread. aSignature is 0 if the addon has none yet.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonStateNotify(EAddonStateNotify aState, uint32_t aSignature) {}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonVolatileDisabled:
		/// 	Called on the addon's thread, when an enabled addon was not loaded because the game was updated.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonVolatileDisabled(const std::string& aName) {}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonLoadAfterRestart:
		/// 	Called on the addon's thread, when a launch-only addon was enabled after the game launch.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonLoadAfterRestart(const std::string& aName) {}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonUpdatedRestart:
		/// 	Called on the addon's thread, when an update was applied, but the loaded addon is locked until restart.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonUpdatedRestart(const std::string& aName) {}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonUpdateAvailable:
		/// 	Called on the addon's thread, when an update was found, but the update mode only notifies.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonUpdateAvailable(const std::string& aName) {}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonCheckedAndUpdated:
		/// 	Called on the addon's thread, when a check queued with CAddon::CheckAndUpdate finished.
		/// 	aIsUpdated is true, if an update was found and applied.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonCheckedAndUpdated(uint32_t aSignature, bool aIsUpdated) {}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonUpdateChecked:
		/// 	Called on the addon's thread, when a check queued with CAddon::CheckUpdate (not scheduled) finished,
		/// 	or with Updated, when an update queued with CAddon::Update was applied.
		/// 	Not called for Updated, if the addon is locked: OnAddonUpdatedRestart was called instead.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAddonUpdateChecked(const std::string& aName, EUpdateCheckResult aResult) {}
	};

	///----------------------------------------------------------------------------------------------------
	/// IAddonStateNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IAddonStateNotifier : public Engine::INotifier<IAddonStateNotifyHandler>
	{
		protected:
		void NotifyAddonState(EAddonStateNotify aState, uint32_t aSignature)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonState/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonStateNotify(aState, aSignature);
			}
		}

		void NotifyAddonVolatileDisabled(const std::string& aName)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonVolatileDisabled/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonVolatileDisabled(aName);
			}
		}

		void NotifyAddonLoadAfterRestart(const std::string& aName)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonLoadAfterRestart/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonLoadAfterRestart(aName);
			}
		}

		void NotifyAddonUpdatedRestart(const std::string& aName)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonUpdatedRestart/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonUpdatedRestart(aName);
			}
		}

		void NotifyAddonUpdateAvailable(const std::string& aName)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonUpdateAvailable/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonUpdateAvailable(aName);
			}
		}

		void NotifyAddonCheckedAndUpdated(uint32_t aSignature, bool aIsUpdated)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonCheckedAndUpdated/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonCheckedAndUpdated(aSignature, aIsUpdated);
			}
		}

		void NotifyAddonUpdateChecked(const std::string& aName, EUpdateCheckResult aResult)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("AddonUpdateChecked/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAddonUpdateChecked(aName, aResult);
			}
		}
	};
}
