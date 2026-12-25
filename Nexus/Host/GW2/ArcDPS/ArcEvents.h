///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcEvents.h
/// Description  :  Events the ArcDPS bridge raises and their payloads.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Raidcore::GW2::ArcDPS
{
	/* Names and payloads are addon ABI. */

	constexpr const char* EV_COMBATEVENT_SQUAD_RAW = "EV_ARCDPS_COMBATEVENT_SQUAD_RAW"; /* EvCombatData_t  */
	constexpr const char* EV_COMBATEVENT_LOCAL_RAW = "EV_ARCDPS_COMBATEVENT_LOCAL_RAW"; /* EvCombatData_t  */

	constexpr const char* EV_ACCOUNT_NAME          = "EV_ACCOUNT_NAME";                 /* const char*     */
	constexpr const char* EV_SELF_JOIN             = "EV_ARCDPS_SELF_JOIN";             /* EvAgentUpdate_t */
	constexpr const char* EV_SELF_LEAVE            = "EV_ARCDPS_SELF_LEAVE";            /* EvAgentUpdate_t */
	constexpr const char* EV_SQUAD_JOIN            = "EV_ARCDPS_SQUAD_JOIN";            /* EvAgentUpdate_t */
	constexpr const char* EV_SQUAD_LEAVE           = "EV_ARCDPS_SQUAD_LEAVE";           /* EvAgentUpdate_t */
	constexpr const char* EV_TARGET_CHANGED        = "EV_ARCDPS_TARGET_CHANGED";        /* EvAgentUpdate_t */

	constexpr const char* EV_UE_SQUAD_UPDATE       = "EV_UNOFFICIAL_EXTRAS_SQUAD_UPDATE"; /* UnofficialExtras::EvSquadUpdate_t */
	constexpr const char* EV_UE_LANGUAGE_CHANGED   = "EV_UNOFFICIAL_EXTRAS_LANGUAGE_CHANGED"; /* int32_t */
	constexpr const char* EV_UE_KEYBIND_CHANGED    = "EV_UNOFFICIAL_EXTRAS_KEYBIND_CHANGED"; /* UnofficialExtras::KeybindChanged_t */
	constexpr const char* EV_UE_CHAT_MESSAGE       = "EV_UNOFFICIAL_EXTRAS_CHAT_MESSAGE"; /* UnofficialExtras::ChatMessage_t */

	struct CombatEvent_t;

	///----------------------------------------------------------------------------------------------------
	/// AgentShort_t Struct
	/// 	ArcDPS' "ag".
	///----------------------------------------------------------------------------------------------------
	struct AgentShort_t
	{
		const char* Name; /* UTF-8, may be null. */
		uintptr_t   ID;
		uint32_t    Profession;
		uint32_t    Specialization;
		uint32_t    IsSelf;
		uint16_t    Team;
	};

	///----------------------------------------------------------------------------------------------------
	/// EvCombatData_t Struct
	///----------------------------------------------------------------------------------------------------
	struct EvCombatData_t
	{
		CombatEvent_t* Event; /* Null for agent updates. */
		AgentShort_t*  Source;
		AgentShort_t*  Destination;
		const char*    SkillName;
		uint64_t       ID;
		uint64_t       Revision;
	};

	///----------------------------------------------------------------------------------------------------
	/// EvAgentUpdate_t Struct
	///----------------------------------------------------------------------------------------------------
	struct EvAgentUpdate_t
	{
		char      AccountName[64];
		char      CharacterName[64];
		uintptr_t ID;
		uintptr_t InstanceID; /* Per map. */
		uint32_t  IsAdded;
		uint32_t  IsTarget;
		uint32_t  IsSelf;
		uint32_t  Profession;
		uint32_t  Specialization;
		uint16_t  Team;
		uint16_t  Subgroup;
	};

	static_assert(sizeof(AgentShort_t)    == 32);
	static_assert(sizeof(EvCombatData_t)  == 48);
	static_assert(sizeof(EvAgentUpdate_t) == 168);
}

namespace Raidcore::GW2::ArcDPS::UnofficialExtras
{
	struct UserInfo_t;
	struct ChatMessage_t;

	///----------------------------------------------------------------------------------------------------
	/// KeybindChanged_t Struct
	///----------------------------------------------------------------------------------------------------
	struct KeybindChanged_t
	{
		int32_t  Identifier;
		uint32_t Index;
		int32_t  DeviceType;
		int32_t  Code;
		int32_t  Modifiers;
	};

	///----------------------------------------------------------------------------------------------------
	/// EvSquadUpdate_t Struct
	///----------------------------------------------------------------------------------------------------
	struct EvSquadUpdate_t
	{
		const UserInfo_t* Users;
		uint64_t          Count;
	};

	///----------------------------------------------------------------------------------------------------
	/// AddonInfo_t Struct
	/// 	What Unofficial Extras passes to a subscriber.
	///----------------------------------------------------------------------------------------------------
	struct AddonInfo_t
	{
		uint32_t    ApiVersion;
		uint32_t    MaxInfoVersion; /* Size of the subscriber info buffer. */
		const char* Version;
		const char* AccountName;    /* Only valid during the call. */
		void*       Module;
	};

	///----------------------------------------------------------------------------------------------------
	/// SubscriberInfoV2_t Struct
	/// 	What a subscriber returns to Unofficial Extras.
	///----------------------------------------------------------------------------------------------------
	struct SubscriberInfoV2_t
	{
		uint32_t    InfoVersion;
		uint32_t    _PAD;
		const char* Name; /* Valid for the lifetime of the subscriber. */
		void        (*SquadUpdate)    (const UserInfo_t* aUsers, uint64_t aCount);
		void        (*LanguageChanged)(int32_t aLanguage);
		void        (*KeybindChanged) (KeybindChanged_t aChange);
		void        (*ChatMessage)    (const ChatMessage_t* aMessage);
	};

	static_assert(sizeof(KeybindChanged_t)   == 20);
	static_assert(sizeof(AddonInfo_t)        == 32);
	static_assert(sizeof(SubscriberInfoV2_t) == 48);
}
