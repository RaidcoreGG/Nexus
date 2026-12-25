///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcBridge.cpp
/// Description  :  Raises Nexus events from ArcDPS and Unofficial Extras callbacks.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ArcBridge.h"

#include <algorithm>
#include <atomic>
#include <cassert>
#include <shared_mutex>
#include <windows.h>

#include "ArcExtensionDef.h"
#include "Core/Logging/LogApi.h"
#include "Host/Common.h"
#include "Services/Async/Clockwork/Clockwork.h"

namespace Raidcore::GW2::ArcDPS
{
	/* The callbacks take no context and stay registered until the game exits, so they may outlive the bridge. */
	static CArcBridge*       s_ArcBridge = nullptr;
	static std::shared_mutex s_BridgeMutex;
	static std::atomic<bool> s_IsRegistered = false;
	static uint32_t          s_ImGuiVersion = 0;

	template<typename TAction>
	static void WithBridge(TAction aAction)
	{
		const std::shared_lock<std::shared_mutex> lock(s_BridgeMutex);

		if (s_ArcBridge)
		{
			aAction(*s_ArcBridge);
		}
	}

	static void OnCombatSquad(CombatEvent_t* aEvent, AgentShort_t* aSource, AgentShort_t* aDestination, const char* aSkillName, uint64_t aID, uint64_t aRevision)
	{
		WithBridge([&](CArcBridge& aBridge)
		{
			aBridge.OnCombat(EV_COMBATEVENT_SQUAD_RAW, { aEvent, aSource, aDestination, aSkillName, aID, aRevision });
		});
	}

	static void OnCombatLocal(CombatEvent_t* aEvent, AgentShort_t* aSource, AgentShort_t* aDestination, const char* aSkillName, uint64_t aID, uint64_t aRevision)
	{
		WithBridge([&](CArcBridge& aBridge)
		{
			aBridge.OnCombat(EV_COMBATEVENT_LOCAL_RAW, { aEvent, aSource, aDestination, aSkillName, aID, aRevision });
		});
	}

	static ExtensionDefRaw_t* InitExtension()
	{
		static const std::string s_Version = Host::GetVersion().string();
		static ExtensionDefRaw_t s_ExtensionDef{};

		s_ExtensionDef.Size         = sizeof(ExtensionDefRaw_t);
		s_ExtensionDef.Signature    = BRIDGE_SIGNATURE;
		s_ExtensionDef.ImGuiVersion = s_ImGuiVersion; /* Nothing is rendered through ArcDPS, so any version matches. */
		s_ExtensionDef.Name         = BRIDGE_NAME;
		s_ExtensionDef.Build        = s_Version.c_str();
		s_ExtensionDef.Combat       = reinterpret_cast<void*>(OnCombatSquad);
		s_ExtensionDef.CombatLocal  = reinterpret_cast<void*>(OnCombatLocal);

		s_IsRegistered = true;

		return &s_ExtensionDef;
	}

	static void ReleaseExtension()
	{
		s_IsRegistered = false;
	}

	namespace UnofficialExtras
	{
		static void OnSquadUpdate(const UserInfo_t* aUsers, uint64_t aCount)
		{
			EvSquadUpdate_t update{ aUsers, aCount };
			WithBridge([&](CArcBridge& aBridge) { aBridge.Raise(EV_UE_SQUAD_UPDATE, &update); });
		}

		static void OnLanguageChanged(int32_t aLanguage)
		{
			WithBridge([&](CArcBridge& aBridge) { aBridge.Raise(EV_UE_LANGUAGE_CHANGED, &aLanguage); });
		}

		static void OnKeybindChanged(KeybindChanged_t aChange)
		{
			WithBridge([&](CArcBridge& aBridge) { aBridge.Raise(EV_UE_KEYBIND_CHANGED, &aChange); });
		}

		static void OnChatMessage(const ChatMessage_t* aMessage)
		{
			WithBridge([&](CArcBridge& aBridge) { aBridge.Raise(EV_UE_CHAT_MESSAGE, aMessage); });
		}

		static void Subscribe(const AddonInfo_t* aAddonInfo, SubscriberInfoV2_t* aSubscriberInfo)
		{
			if (!aAddonInfo || !aSubscriberInfo) { return; }

			if (aAddonInfo->ApiVersion != 2 || aAddonInfo->MaxInfoVersion < 2)
			{
				Core::LogWarning("ArcDPS", "Unsupported Unofficial Extras version. API %u, info %u.", aAddonInfo->ApiVersion, aAddonInfo->MaxInfoVersion);
				return;
			}

			WithBridge([&](CArcBridge& aBridge) { aBridge.OnAccountName(aAddonInfo->AccountName); });

			aSubscriberInfo->InfoVersion     = 2;
			aSubscriberInfo->Name            = BRIDGE_NAME;
			aSubscriberInfo->SquadUpdate     = OnSquadUpdate;
			aSubscriberInfo->LanguageChanged = OnLanguageChanged;
			aSubscriberInfo->KeybindChanged  = OnKeybindChanged;
			aSubscriberInfo->ChatMessage     = OnChatMessage;
		}
	}

	CArcBridge::CArcBridge(Engine::CEventApi* aEventApi) : Core::ILogChannel("ArcDPS")
	{
		assert(aEventApi);
		assert(!s_ArcBridge);

		this->EventApi = aEventApi;

		{
			const std::unique_lock<std::shared_mutex> lock(s_BridgeMutex);
			s_ArcBridge = this;
		}

		this->Attach();
	}

	CArcBridge::~CArcBridge()
	{
		this->Detach();

		const std::unique_lock<std::shared_mutex> lock(s_BridgeMutex);
		s_ArcBridge = nullptr;
	}

	bool CArcBridge::IsRegistered()
	{
		return s_IsRegistered;
	}

	void CArcBridge::OnCombat(const char* aIdentifier, EvCombatData_t aData)
	{
		this->Raise(aIdentifier, &aData);

		if (!aData.Event)
		{
			this->OnAgentUpdate(aData.Source, aData.Destination);
		}
	}

	void CArcBridge::OnAccountName(const char* aAccountName)
	{
		if (!aAccountName) { return; }

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			if (!this->AccountName.empty()) { return; }

			this->AccountName = aAccountName;
		}

		this->Raise(EV_ACCOUNT_NAME, this->AccountName.c_str());
	}

	void CArcBridge::Raise(const char* aIdentifier, const void* aEventData)
	{
		this->EventApi->Raise(aIdentifier, const_cast<void*>(aEventData));
	}

	void CArcBridge::OnReplayRequestNotify(EReplay aReplay)
	{
		const char*                  identifier = nullptr;
		std::vector<EvAgentUpdate_t> agents;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			switch (aReplay)
			{
				case EReplay::AccountName:
				{
					if (this->AccountName.empty()) { return; }

					identifier = EV_ACCOUNT_NAME;
					break;
				}
				case EReplay::Self:
				{
					if (this->Self.ID == 0) { return; }

					identifier = EV_SELF_JOIN;
					agents.push_back(this->Self);
					break;
				}
				case EReplay::Squad:
				{
					if (this->Squad.empty()) { return; }

					identifier = EV_SQUAD_JOIN;
					agents = this->Squad;
					break;
				}
				case EReplay::Target:
				{
					if (this->LastTarget.ID == 0) { return; }

					identifier = EV_TARGET_CHANGED;
					agents.push_back(this->LastTarget);
					break;
				}
				default:
				{
					return;
				}
			}
		}

		/* Addons expect the replay after their request returned. */
		Clockwork::Run<void>(Clockwork::ETaskPriority::Normal, [this, aReplay, identifier, agents = std::move(agents)](Clockwork::CancellationToken aToken)
		{
			if (aReplay == EReplay::AccountName)
			{
				this->Raise(identifier, this->AccountName.c_str());
				return;
			}

			for (const EvAgentUpdate_t& agent : agents)
			{
				EvAgentUpdate_t update = agent;
				this->Raise(identifier, &update);
			}
		});
	}

	void CArcBridge::OnAgentUpdate(const AgentShort_t* aSource, const AgentShort_t* aDestination)
	{
		EvAgentUpdate_t update{};

		if (aSource)
		{
			update.ID         = aSource->ID;
			update.IsAdded    = aSource->Profession;
			update.IsTarget   = aSource->Specialization;
			update.Team       = aSource->Team;

			if (aSource->Name)
			{
				strncpy_s(update.CharacterName, aSource->Name, _TRUNCATE);
			}
		}

		if (aDestination)
		{
			update.InstanceID     = aDestination->ID;
			update.IsSelf         = aDestination->IsSelf;
			update.Profession     = aDestination->Profession;
			update.Specialization = aDestination->Specialization;
			update.Subgroup       = aDestination->Team;

			if (aDestination->Name)
			{
				strncpy_s(update.AccountName, aDestination->Name, _TRUNCATE);
			}
		}

		const char* identifier = nullptr;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			auto member = std::find_if(this->Squad.begin(), this->Squad.end(), [&update](const EvAgentUpdate_t& aMember)
			{
				return aMember.ID == update.ID;
			});

			if (update.IsTarget)
			{
				identifier = EV_TARGET_CHANGED;
				this->LastTarget = update;
			}
			else if (update.IsAdded && update.IsSelf)
			{
				identifier = EV_SELF_JOIN;
				this->Self = update;
			}
			else if (update.IsAdded)
			{
				identifier = EV_SQUAD_JOIN;

				if (member != this->Squad.end())
				{
					*member = update;
				}
				else
				{
					this->Squad.push_back(update);
				}
			}
			else if (this->Self.ID != 0 && this->Self.ID == update.ID)
			{
				identifier = EV_SELF_LEAVE;
				strcpy_s(update.AccountName, this->Self.AccountName);
				strcpy_s(update.CharacterName, this->Self.CharacterName);
				update.IsSelf = 1;
				this->Squad.clear();
			}
			else if (member != this->Squad.end())
			{
				identifier = EV_SQUAD_LEAVE;
				strcpy_s(update.AccountName, member->AccountName);
				strcpy_s(update.CharacterName, member->CharacterName);
				this->Squad.erase(member);
			}
		}

		if (!identifier) { return; }

		this->Raise(identifier, &update);

		if (identifier == EV_SELF_JOIN)
		{
			this->OnAccountName(update.AccountName);
		}
	}
}

extern "C" void* get_init_addr(char* aArcVersion, void* aImGuiContext, void* aSwapChain, HANDLE aArcModule, void* aMallocFn, void* aFreeFn, uint32_t aImGuiVersion)
{
	Raidcore::GW2::ArcDPS::s_ImGuiVersion = aImGuiVersion;
	return reinterpret_cast<void*>(Raidcore::GW2::ArcDPS::InitExtension);
}

extern "C" void* get_release_addr(uint32_t aReason)
{
	return reinterpret_cast<void*>(Raidcore::GW2::ArcDPS::ReleaseExtension);
}

extern "C" void arcdps_unofficial_extras_subscriber_init(const Raidcore::GW2::ArcDPS::UnofficialExtras::AddonInfo_t* aAddonInfo, Raidcore::GW2::ArcDPS::UnofficialExtras::SubscriberInfoV2_t* aSubscriberInfo)
{
	Raidcore::GW2::ArcDPS::UnofficialExtras::Subscribe(aAddonInfo, aSubscriberInfo);
}
