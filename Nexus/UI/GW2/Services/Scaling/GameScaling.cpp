///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameScaling.cpp
/// Description  :  Combines the UI scaling with the game's UI scale and publishes it through NexusLink.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "GameScaling.h"

#include "Engine/DataLink/DlApi.h"
#include "Host/GW2/Addons/API/NexusLink.h"
#include "Host/GW2/Mumble/MblReader.h"
#include "UI/Services/Scaling/Scaling.h"

namespace Raidcore::UI
{
	CGameScaling::CGameScaling(Engine::CDataLinkApi* aDataLink, UI::CScaling* aScaling)
	{
		this->DataLink = aDataLink;
		this->UiScale  = aScaling->GetScale();

		this->Publish();

		this->INotifyHandler<GW2::IMumbleIdentityNotifyHandler>::Attach(GW2::MUMBLEIDENTITY_PRIO_SCALING);
		this->INotifyHandler<UI::IScalingUpdateNotifyHandler>::Attach();
	}

	CGameScaling::~CGameScaling()
	{
		this->INotifyHandler<UI::IScalingUpdateNotifyHandler>::Detach();
		this->INotifyHandler<GW2::IMumbleIdentityNotifyHandler>::Detach();
	}

	void CGameScaling::OnMumbleIdentityNotify(const Mumble::IdentityV2& aIdentity)
	{
		float currScaling = GW2::GetScalingFactor(aIdentity.UISize);

		if (this->LastUIScale.Get() != currScaling)
		{
			this->LastUIScale.Set(currScaling);
			this->Publish();
		}
	}

	void CGameScaling::OnScalingUpdateNotify(float aScale)
	{
		this->UiScale = aScale;
		this->Publish();
	}

	void CGameScaling::Publish()
	{
		GW2::NexusLinkData_t* nexusLink = static_cast<GW2::NexusLinkData_t*>(this->DataLink->GetResource(GW2::DL_NEXUS_LINK));

		if (!nexusLink) { return; }

		nexusLink->Scaling = this->LastUIScale.Get() * this->UiScale;
	}
}
