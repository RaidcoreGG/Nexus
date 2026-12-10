///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MblReader.cpp
/// Description  :  Provides Mumble API events and extended data.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "MblReader.h"

#include "Services/Async/Clockwork/Clockwork.h"

#pragma warning(push, 0)
#include "Services/Json/nlohmann/json.hpp"
#pragma warning(pop)
using json = nlohmann::json;

#include "Core/Platform/Common/CmdLine.h"
#include "MblExtensions.h"

namespace Raidcore::GW2
{
	CMumbleReader::CMumbleReader(Engine::CDataLinkApi* aDataLink, Engine::CEventApi* aEventApi, Engine::Graphics::RenderContext_t* aRenderContext) : Core::ILogChannel("MumbleReader")
	{
		assert(aDataLink);
		assert(aEventApi);
		assert(aRenderContext);

		this->DataLinkApi = aDataLink;
		this->EventApi = aEventApi;
		this->RenderContext = aRenderContext;

		this->Name = Core::CmdLine::GetArgumentValue("-mumble");

		if (this->Name.empty())
		{
			this->Name = "MumbleLink";
		}

		/* share the linked mem regardless whether it's disabled, for dependant addons */
		this->MumbleLink     = (Mumble::Data*)    this->DataLinkApi->ShareResource(DL_MUMBLE_LINK,          sizeof(Mumble::Data),     this->Name.c_str(), true);
		this->MumbleIdentity = (Mumble::Identity*)this->DataLinkApi->ShareResource(DL_MUMBLE_LINK_IDENTITY, sizeof(Mumble::Identity), "",                 false);
		this->NexusLink      = (NexusLinkData_t*) this->DataLinkApi->ShareResource(DL_NEXUS_LINK,           sizeof(NexusLinkData_t),  "",                 true);

		if (this->Name != "0")
		{
			Clockwork::Schedule(std::chrono::milliseconds{ 50 }, [this](Clockwork::CancellationToken aToken)
			{
				this->AdvanceIdentity();
			});
			Clockwork::Schedule(std::chrono::milliseconds{ 100 }, [this](Clockwork::CancellationToken aToken)
			{
				this->AdvanceDerived();
			});
		}
	}

	CMumbleReader::~CMumbleReader()
	{
	}

	std::string CMumbleReader::GetName()
	{
		return this->Name;
	}

	bool CMumbleReader::IsDisabled() const
	{
		return this->Name == "0";
	}

	Mumble::Data* CMumbleReader::GetMumbleData() const
	{
		return this->MumbleLink;
	}

	Mumble::Identity* CMumbleReader::GetMumbleIdentity() const
	{
		return this->MumbleIdentity;
	}

	NexusLinkData_t* CMumbleReader::GetNexusLink() const
	{
		return this->NexusLink;
	}

	void CMumbleReader::AdvanceIdentity()
	{
		if (this->MumbleLink->Identity[0])
		{
			/* cache identity */
			this->PreviousIdentity = *this->MumbleIdentity;

			try
			{
				/* parse and assign current identity */
				json j = json::parse(this->MumbleLink->Identity);
				strcpy(this->MumbleIdentity->Name, j["name"].get<std::string>().c_str());
				j["profession"].get_to(this->MumbleIdentity->Profession);
				j["spec"].get_to(this->MumbleIdentity->Specialization);
				j["race"].get_to(this->MumbleIdentity->Race);
				j["map_id"].get_to(this->MumbleIdentity->MapID);
				j["world_id"].get_to(this->MumbleIdentity->WorldID);
				j["team_color_id"].get_to(this->MumbleIdentity->TeamColorID);
				j["commander"].get_to(this->MumbleIdentity->IsCommander);
				j["fov"].get_to(this->MumbleIdentity->FOV);
				j["uisz"].get_to(this->MumbleIdentity->UISize);

				//this->LogTrace("CMumbleReader::AdvanceIdentity()");
			}
			catch (json::parse_error& ex)
			{
				this->LogTrace("MumbleLink could not be parsed. Parse Error: %s", ex.what());
			}
			catch (json::type_error& ex)
			{
				this->LogTrace("MumbleLink could not be parsed. Type Error: %s", ex.what());
			}
			catch (...)
			{
				this->LogTrace("MumbleLink could not be parsed. Unknown Error.");
			}

			/* notify (also notifies the GUI to update its scaling factor) */
			if (*this->MumbleIdentity != this->PreviousIdentity)
			{
				this->NotifyMumbleIdentity(*this->MumbleIdentity);
				this->EventApi->Raise(EV_MUMBLE_IDENTITY_UPDATED, this->MumbleIdentity);
			}
		}
	}

	void CMumbleReader::AdvanceDerived()
	{
		Engine::Graphics::RenderContext_t* renderer = this->RenderContext;

		bool tickChanged  = this->PreviousTick != this->MumbleLink->UITick;
		bool gameFrozen   = this->PreviousFrameCounter == renderer->Metrics.FrameCount;

		/* Either the ui is ticking or the ui *was* ticking and the game is frozen. */
		this->NexusLink->IsGameplay     = tickChanged || (gameFrozen && this->NexusLink->IsGameplay);
		this->NexusLink->IsMoving       = this->PreviousAvatarPosition != this->MumbleLink->AvatarPosition;
		this->NexusLink->IsCameraMoving = this->PreviousCameraFront != this->MumbleLink->CameraFront;

		this->PreviousFrameCounter   = renderer->Metrics.FrameCount;
		this->PreviousTick           = this->MumbleLink->UITick;
		this->PreviousAvatarPosition = this->MumbleLink->AvatarPosition;
		this->PreviousCameraFront    = this->MumbleLink->CameraFront;

		//this->LogTrace("CMumbleReader::AdvanceDerived()");
	}
}
