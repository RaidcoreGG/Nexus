///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameScaling.h
/// Description  :  Combines the UI scaling with the game's UI scale and publishes it through NexusLink.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Host/GW2/Mumble/MblConst.h"
#include "Host/GW2/Mumble/MblNotify.h"
#include "Services/Preferences/PrefSetting.h"
#include "UI/Services/Scaling/ScalingNotify.h"

namespace Raidcore::Engine
{
	class CDataLinkApi;
}

namespace Raidcore::UI
{
	class CScaling;

	///----------------------------------------------------------------------------------------------------
	/// CGameScaling Class
	///----------------------------------------------------------------------------------------------------
	class CGameScaling
		: public GW2::IMumbleIdentityNotifyHandler
		, public UI::IScalingUpdateNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CGameScaling(Engine::CDataLinkApi* aDataLink, UI::CScaling* aScaling);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CGameScaling();

		///----------------------------------------------------------------------------------------------------
		/// OnMumbleIdentityNotify:
		/// 	Updates the game UI scale.
		///----------------------------------------------------------------------------------------------------
		void OnMumbleIdentityNotify(const Mumble::IdentityV2& aIdentity) override;

		///----------------------------------------------------------------------------------------------------
		/// OnScalingUpdateNotify:
		/// 	Updates the DPI and minimum resolution scaling.
		///----------------------------------------------------------------------------------------------------
		void OnScalingUpdateNotify(float aScale) override;

		private:
		Engine::CDataLinkApi* DataLink = nullptr;
		float                 UiScale  = 1.0f;

		Services::CSetting<float> LastUIScale{ "LastUIScale", GW2::SC_NORMAL };

		///----------------------------------------------------------------------------------------------------
		/// Publish:
		/// 	Writes the combined scaling to NexusLink.
		///----------------------------------------------------------------------------------------------------
		void Publish();
	};
}
