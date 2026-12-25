///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcBridge.h
/// Description  :  Raises Nexus events from ArcDPS and Unofficial Extras callbacks.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <vector>

#include "ArcEvents.h"
#include "ArcNotify.h"
#include "Core/Logging/LogChannel.h"
#include "Engine/Events/EvtApi.h"

namespace Raidcore::GW2::ArcDPS
{
	/* Signature and name of the former arcdps_integration64.dll, so ArcDPS never runs both. */
	constexpr uint32_t    BRIDGE_SIGNATURE = 0xFED81763;
	constexpr const char* BRIDGE_NAME      = "Nexus";

	///----------------------------------------------------------------------------------------------------
	/// CArcBridge Class
	/// 	Nexus itself is the ArcDPS extension and Unofficial Extras subscriber, through the exports
	/// 	get_init_addr, get_release_addr and arcdps_unofficial_extras_subscriber_init.
	///----------------------------------------------------------------------------------------------------
	class CArcBridge
		: public Core::ILogChannel
		, public IReplayRequestNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CArcBridge(Engine::CEventApi* aEventApi);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		/// 	Waits for callbacks that are still running.
		///----------------------------------------------------------------------------------------------------
		~CArcBridge();

		///----------------------------------------------------------------------------------------------------
		/// IsRegistered:
		/// 	Returns true, if ArcDPS initialized Nexus as an extension.
		///----------------------------------------------------------------------------------------------------
		static bool IsRegistered();

		///----------------------------------------------------------------------------------------------------
		/// OnCombat:
		/// 	Raises the raw event, and the agent event if it is an agent update.
		///----------------------------------------------------------------------------------------------------
		void OnCombat(const char* aIdentifier, EvCombatData_t aData);

		///----------------------------------------------------------------------------------------------------
		/// OnAccountName:
		/// 	Raises the account name, the first time it is known.
		///----------------------------------------------------------------------------------------------------
		void OnAccountName(const char* aAccountName);

		///----------------------------------------------------------------------------------------------------
		/// Raise:
		/// 	Raises an event for all addons.
		///----------------------------------------------------------------------------------------------------
		void Raise(const char* aIdentifier, const void* aEventData);

		///----------------------------------------------------------------------------------------------------
		/// OnReplayRequestNotify:
		/// 	Raises the last known state again, on another thread.
		///----------------------------------------------------------------------------------------------------
		void OnReplayRequestNotify(EReplay aReplay) override;

		private:
		Engine::CEventApi*           EventApi = nullptr;

		/* Never held while raising: subscribers may request a replay. */
		std::mutex                   Mutex;
		std::string                  AccountName; /* Set once, addons may keep the pointer. */
		EvAgentUpdate_t              Self       = {};
		EvAgentUpdate_t              LastTarget = {};
		std::vector<EvAgentUpdate_t> Squad;

		///----------------------------------------------------------------------------------------------------
		/// OnAgentUpdate:
		/// 	Tracks self, squad and target, and raises the matching event.
		///----------------------------------------------------------------------------------------------------
		void OnAgentUpdate(const AgentShort_t* aSource, const AgentShort_t* aDestination);
	};
}
