///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  EvtRouter.h
/// Description  :  Routes events raised by other addons to engine notifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Core/Logging/LogChannel.h"
#include "Engine/Events/EvtApi.h"
#include "Host/GW2/ArcDPS/ArcNotify.h"
#include "Host/GW2/Inputs/GameBinds/GbNotify.h"
#include "UI/Services/Localization/LoclNotify.h"

namespace Raidcore::GW2
{
	constexpr const char* EV_UE_KB_CH       = "EV_UNOFFICIAL_EXTRAS_KEYBIND_CHANGED";
	constexpr const char* EV_UE_LANGUAGE_CH = "EV_UNOFFICIAL_EXTRAS_LANGUAGE_CHANGED";

	constexpr const char* EV_REQUEST_ACCOUNT_NAME  = "EV_REQUEST_ACCOUNT_NAME";
	constexpr const char* EV_REPLAY_SELF_JOIN      = "EV_REPLAY_ARCDPS_SELF_JOIN";
	constexpr const char* EV_REPLAY_SQUAD_JOIN     = "EV_REPLAY_ARCDPS_SQUAD_JOIN";
	constexpr const char* EV_REPLAY_TARGET_CHANGED = "EV_REPLAY_ARCDPS_TARGET_CHANGED";

	///----------------------------------------------------------------------------------------------------
	/// CEventRouter Class
	/// 	Owns every subscription to events from other addons. Validates their payloads and forwards them
	/// 	as notifications, so components never subscribe to external events themselves.
	///----------------------------------------------------------------------------------------------------
	class CEventRouter
		: public Core::ILogChannel
		, public GW2::IGameBindChangedNotifier
		, public UI::IGameLanguageNotifier
		, public ArcDPS::IReplayRequestNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CEventRouter(Engine::CEventApi* aEventApi);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CEventRouter();

		private:
		Engine::CEventApi* EventApi = nullptr;

		///----------------------------------------------------------------------------------------------------
		/// OnUEKeybindChanged:
		/// 	Unofficial Extras: a game bind was changed in the game.
		///----------------------------------------------------------------------------------------------------
		static void OnUEKeybindChanged(void* aEventData);

		///----------------------------------------------------------------------------------------------------
		/// OnUELanguageChanged:
		/// 	Unofficial Extras: the game language changed.
		///----------------------------------------------------------------------------------------------------
		static void OnUELanguageChanged(void* aEventData);

		///----------------------------------------------------------------------------------------------------
		/// OnReplayRequest:
		/// 	An addon asks for the last known ArcDPS state. The request has no payload.
		///----------------------------------------------------------------------------------------------------
		template<ArcDPS::EReplay Replay>
		static void OnReplayRequest(void* aEventData);
	};
}
