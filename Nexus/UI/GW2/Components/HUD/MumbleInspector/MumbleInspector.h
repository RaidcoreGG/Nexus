///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MumbleInspector.h
/// Description  :  Contains the content of the mumble data overlay.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Engine/DataLink/DlApi.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Host/GW2/Mumble/Link/Mumble.h"

#include "Host/GW2/Addons/API/NexusLink.h"
#include "UI/Controls/CtlComponent.h"

namespace Raidcore::UI
{
	constexpr const char* KB_MUMBLEOVERLAY = "KB_MUMBLEOVERLAY";

	class CMumbleOverlay : public UI::IComponent
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnInputBind:
		/// 	Toggles the overlay on KB_MUMBLEOVERLAY.
		///----------------------------------------------------------------------------------------------------
		static void OnInputBind(const char* aIdentifier);

		CMumbleOverlay(Engine::CDataLinkApi* aDataLink, Engine::Input::CInputBindApi* aInputBindApi);
		~CMumbleOverlay();

		void Render() override;

		///----------------------------------------------------------------------------------------------------
		/// Toggle:
		/// 	Shows or hides the overlay.
		///----------------------------------------------------------------------------------------------------
		void Toggle();

		private:
		Engine::CDataLinkApi* DataLink = nullptr;
		Engine::Input::CInputBindApi* InputBindApi = nullptr;
		Mumble::Data*     MumbleLink;
		Mumble::IdentityV2* MumbleIdentity;
		GW2::NexusLinkData_t*    NexusLink;
	};
}
