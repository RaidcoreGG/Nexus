///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MblReader.cpp
/// Description  :  Shares the MumbleLink and parses its identity.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "MblReader.h"

#include <cstring>
#include <cwchar>
#include <iterator>

#pragma warning(push, 0)
#include "Services/Json/nlohmann/json.hpp"
#pragma warning(pop)
using json = nlohmann::json;

#include "Core/Platform/Common/CmdLine.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// ToLegacyIdentity:
	/// 	Returns the identity in the layout of older addons, the name cut at a whole UTF-8 character.
	///----------------------------------------------------------------------------------------------------
	static Mumble::Identity ToLegacyIdentity(const Mumble::IdentityV2& aIdentity)
	{
		Mumble::Identity legacy{};

		size_t length = strnlen(aIdentity.Name, std::size(aIdentity.Name));

		if (length >= std::size(legacy.Name))
		{
			length = std::size(legacy.Name) - 1;

			/* Cut before the lead byte if the first dropped byte continues a multi-byte character. */
			while (length > 0 && (aIdentity.Name[length] & 0xC0) == 0x80) { length--; }
		}

		memcpy(legacy.Name, aIdentity.Name, length);

		legacy.Profession     = aIdentity.Profession;
		legacy.Specialization = aIdentity.Specialization;
		legacy.Race           = aIdentity.Race;
		legacy.MapID          = aIdentity.MapID;
		legacy.WorldID        = aIdentity.WorldID;
		legacy.TeamColorID    = aIdentity.TeamColorID;
		legacy.IsCommander    = aIdentity.IsCommander;
		legacy.FOV            = aIdentity.FOV;
		legacy.UISize         = aIdentity.UISize;

		return legacy;
	}

	CMumbleReader::CMumbleReader(Engine::CDataLinkApi* aDataLink, Engine::CEventApi* aEventApi) : Core::ILogChannel("MumbleReader")
	{
		assert(aDataLink);
		assert(aEventApi);

		this->DataLinkApi = aDataLink;
		this->EventApi = aEventApi;

		this->Name = Core::CmdLine::GetArgumentValue("-mumble");

		if (this->Name.empty())
		{
			this->Name = "MumbleLink";
		}

		/* share the linked mem regardless whether it's disabled, for dependant addons */
		this->MumbleLink     = (Mumble::Data*)      this->DataLinkApi->ShareResource(DL_MUMBLE_LINK,             sizeof(Mumble::Data),       this->Name.c_str(), true);
		this->LegacyIdentity = (Mumble::Identity*)  this->DataLinkApi->ShareResource(DL_MUMBLE_LINK_IDENTITY,    sizeof(Mumble::Identity),   "",                 false);
		this->MumbleIdentity = (Mumble::IdentityV2*)this->DataLinkApi->ShareResource(DL_MUMBLE_LINK_IDENTITY_V2, sizeof(Mumble::IdentityV2), "",                 false);

		if (!this->IsDisabled())
		{
			this->Attach(Engine::ADVANCE_PRIO_MUMBLE);
		}
	}

	CMumbleReader::~CMumbleReader()
	{
		this->Detach();
	}

	std::string CMumbleReader::GetName()
	{
		return this->Name;
	}

	bool CMumbleReader::IsDisabled() const
	{
		return this->Name == "0";
	}

	Mumble::Data* CMumbleReader::GetData() const
	{
		return this->MumbleLink;
	}

	Mumble::IdentityV2* CMumbleReader::GetIdentity() const
	{
		return this->MumbleIdentity;
	}

	Mumble::Identity* CMumbleReader::GetLegacyIdentity() const
	{
		return this->LegacyIdentity;
	}

	void CMumbleReader::OnAdvanceNotify()
	{
		const wchar_t* text = this->MumbleLink->Identity;

		if (!text[0]) { return; }
		if (wcsncmp(text, this->LastIdentityText, std::size(this->LastIdentityText)) == 0) { return; }

		wcsncpy_s(this->LastIdentityText, text, _TRUNCATE);

		Mumble::IdentityV2 identity{};

		try
		{
			json j = json::parse(this->LastIdentityText);
			strncpy_s(identity.Name, j["name"].get<std::string>().c_str(), _TRUNCATE);
			j["profession"].get_to(identity.Profession);
			j["spec"].get_to(identity.Specialization);
			j["race"].get_to(identity.Race);
			j["map_id"].get_to(identity.MapID);
			j["world_id"].get_to(identity.WorldID);
			j["team_color_id"].get_to(identity.TeamColorID);
			j["commander"].get_to(identity.IsCommander);
			j["fov"].get_to(identity.FOV);
			j["uisz"].get_to(identity.UISize);
		}
		catch (json::parse_error& ex)
		{
			this->LogTrace("MumbleLink could not be parsed. Parse Error: %s", ex.what());
			return;
		}
		catch (json::type_error& ex)
		{
			this->LogTrace("MumbleLink could not be parsed. Type Error: %s", ex.what());
			return;
		}
		catch (...)
		{
			this->LogTrace("MumbleLink could not be parsed. Unknown Error.");
			return;
		}

		*this->MumbleIdentity = identity;
		*this->LegacyIdentity = ToLegacyIdentity(identity);

		this->NotifyMumbleIdentity(identity);
		this->EventApi->Raise(EV_MUMBLE_IDENTITY_UPDATED, this->LegacyIdentity);
		this->EventApi->Raise(EV_MUMBLE_IDENTITY_UPDATED_V2, this->MumbleIdentity);
	}
}
