///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  NxlManager.cpp
/// Description  :  Contains the NexusLink manager.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "NxlManager.h"

#include <cassert>

#include "Engine/Graphics/Textures/TxLoader.h"
#include "Host/GW2/Mumble/MblExtensions.h"

namespace Raidcore::GW2
{
	CNexusLinkMgr::CNexusLinkMgr(Engine::CDataLinkApi* aDataLink, CMumbleReader* aMumbleReader)
	{
		assert(aDataLink);
		assert(aMumbleReader);

		this->MumbleLink = aMumbleReader->GetData();
		this->NexusLink  = (NexusLinkData_t*)aDataLink->ShareResource(DL_NEXUS_LINK, sizeof(NexusLinkData_t), "", true);

		if (!aMumbleReader->IsDisabled())
		{
			/* Texture callbacks are addon code, which reads both links. */
			this->Attach<Engine::NotifyAfter<CMumbleReader>, Engine::NotifyBefore<Engine::Graphics::CTextureLoader>>();
		}
	}

	CNexusLinkMgr::~CNexusLinkMgr()
	{
		this->Detach();
	}

	NexusLinkData_t* CNexusLinkMgr::GetNexusLink() const
	{
		return this->NexusLink;
	}

	void CNexusLinkMgr::OnAdvanceNotify()
	{
		std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

		if (now < this->NextDerive) { return; }

		this->NextDerive = now + NEXUSLINK_DERIVED_INTERVAL;

		/* No advance runs while the game presents no frames, so a frozen game keeps the last state. */
		this->NexusLink->IsGameplay     = this->PreviousTick != this->MumbleLink->UITick;
		this->NexusLink->IsMoving       = this->PreviousAvatarPosition != this->MumbleLink->AvatarPosition;
		this->NexusLink->IsCameraMoving = this->PreviousCameraFront != this->MumbleLink->CameraFront;

		this->PreviousTick           = this->MumbleLink->UITick;
		this->PreviousAvatarPosition = this->MumbleLink->AvatarPosition;
		this->PreviousCameraFront    = this->MumbleLink->CameraFront;
	}
}
