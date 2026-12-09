///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Alerts.h
/// Description  :  Contains the logic for the Alerts HUD element.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "UI/Services/Alerts/AlertNotify.h"
#include "Host/GW2/Addons/AddNotify.h"
#include "Host/GW2/Addons/API/NexusLink.h"
#include "Host/GW2/Updater/UpdNotify.h"
#include "Engine/DataLink/DlApi.h"
#include "Engine/Graphics/Renderer/RdrContext.h"
#include "UI/Controls/CtlComponent.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CAlerts Class
	///----------------------------------------------------------------------------------------------------
	class CAlerts : public UI::IComponent, public GW2::IAddonStateNotifyHandler, public GW2::IUpdateNotifyHandler, public UI::IAlertNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CAlerts(Engine::CDataLinkApi* aDataLink, Engine::Graphics::RenderContext_t* aRenderContext);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CAlerts();

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Renders the Alerts.
		///----------------------------------------------------------------------------------------------------
		void Render() override;

		///----------------------------------------------------------------------------------------------------
		/// Notify:
		/// 	Queues a new alert.
		///----------------------------------------------------------------------------------------------------
		void Notify(EAlertType aType, const char* aMessage);

		///----------------------------------------------------------------------------------------------------
		/// OnAlertNotify:
		/// 	Queues an alert another component raised.
		///----------------------------------------------------------------------------------------------------
		void OnAlertNotify(const AlertMessage_t& aAlert) override;

		///----------------------------------------------------------------------------------------------------
		/// Notify:
		/// 	Queues a new alert, joined from strings and display strings. Display strings are translated
		/// 	when the alert is shown, so this is safe from any thread.
		///----------------------------------------------------------------------------------------------------
		template<typename... Args>
		void Notify(EAlertType aType, Args&&... aParts)
		{
			AlertMessage_t alert{ aType };
			(alert.Parts.emplace_back(AlertPart_t(std::forward<Args>(aParts))), ...);
			this->Enqueue(std::move(alert));
		}

		///----------------------------------------------------------------------------------------------------
		/// OnAddonVolatileDisabled:
		/// 	Alerts the game update, once, and that the addon was disabled.
		///----------------------------------------------------------------------------------------------------
		void OnAddonVolatileDisabled(const std::string& aName) override;

		///----------------------------------------------------------------------------------------------------
		/// OnAddonLoadAfterRestart:
		/// 	Alerts that the addon loads after restarting.
		///----------------------------------------------------------------------------------------------------
		void OnAddonLoadAfterRestart(const std::string& aName) override;

		///----------------------------------------------------------------------------------------------------
		/// OnAddonUpdatedRestart:
		/// 	Alerts that the update takes effect after restarting.
		///----------------------------------------------------------------------------------------------------
		void OnAddonUpdatedRestart(const std::string& aName) override;

		///----------------------------------------------------------------------------------------------------
		/// OnAddonUpdateAvailable:
		/// 	Alerts that an update is available.
		///----------------------------------------------------------------------------------------------------
		void OnAddonUpdateAvailable(const std::string& aName) override;

		///----------------------------------------------------------------------------------------------------
		/// OnAddonUpdateChecked:
		/// 	Alerts the result of an on-demand update check.
		///----------------------------------------------------------------------------------------------------
		void OnAddonUpdateChecked(const std::string& aName, GW2::EUpdateCheckResult aResult) override;

		///----------------------------------------------------------------------------------------------------
		/// OnSelfUpdated:
		/// 	Alerts that Nexus was updated and takes effect after restarting.
		///----------------------------------------------------------------------------------------------------
		void OnSelfUpdated() override;

		private:
		Engine::Graphics::RenderContext_t* RenderContext = nullptr;

		GW2::NexusLinkData_t*            NexusLink;

		///----------------------------------------------------------------------------------------------------
		/// Enqueue:
		/// 	Queues the alert, or restarts the fade out if it is the same as the current one.
		///----------------------------------------------------------------------------------------------------
		void Enqueue(AlertMessage_t&& aAlert);

		std::mutex                  Mutex;
		std::vector<AlertMessage_t> Queue;

		float                       Opacity = 1.0f;

		std::atomic<bool>           HasAlertedGameUpdate{};
	};
}
