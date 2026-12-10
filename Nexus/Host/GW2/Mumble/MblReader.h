///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MblReader.h
/// Description  :  Shares the MumbleLink and parses its identity.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "Host/GW2/Mumble/Link/Mumble.h"

#include "Engine/DataLink/DlApi.h"
#include "Engine/Events/EvtApi.h"
#include "Engine/Runtime/AdvanceNotify.h"
#include "Core/Logging/LogChannel.h"
#include "MblNotify.h"

namespace Raidcore::GW2
{
	constexpr const char* DL_MUMBLE_LINK             = "DL_MUMBLE_LINK";
	constexpr const char* DL_MUMBLE_LINK_IDENTITY       = "DL_MUMBLE_LINK_IDENTITY";       /* Mumble::Identity, name truncated */
	constexpr const char* DL_MUMBLE_LINK_IDENTITY_V2    = "DL_MUMBLE_LINK_IDENTITY_V2";    /* Mumble::IdentityV2               */
	constexpr const char* EV_MUMBLE_IDENTITY_UPDATED    = "EV_MUMBLE_IDENTITY_UPDATED";    /* Mumble::Identity*                */
	constexpr const char* EV_MUMBLE_IDENTITY_UPDATED_V2 = "EV_MUMBLE_IDENTITY_UPDATED_V2"; /* Mumble::IdentityV2*              */

	///----------------------------------------------------------------------------------------------------
	/// CMumbleReader Class
	/// 	Shares the MumbleLink and parses its identity on the engine advance.
	///----------------------------------------------------------------------------------------------------
	class CMumbleReader : public Core::ILogChannel, public IMumbleIdentityNotifier, public Engine::IAdvanceNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CMumbleReader(Engine::CDataLinkApi* aDataLink, Engine::CEventApi* aEventApi);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CMumbleReader();

		///----------------------------------------------------------------------------------------------------
		/// GetName:
		/// 	Returns the name of the MumbleLink file.
		///----------------------------------------------------------------------------------------------------
		std::string GetName();

		///----------------------------------------------------------------------------------------------------
		/// IsDisabled:
		/// 	Returns whether the MumbleLink API is explicitly disabled.
		///----------------------------------------------------------------------------------------------------
		bool IsDisabled() const;

		///----------------------------------------------------------------------------------------------------
		/// GetData:
		/// 	Returns a pointer to the mumble link data.
		///----------------------------------------------------------------------------------------------------
		Mumble::Data* GetData() const;

		///----------------------------------------------------------------------------------------------------
		/// GetIdentity:
		/// 	Returns a pointer to the parsed mumble identity data.
		///----------------------------------------------------------------------------------------------------
		Mumble::IdentityV2* GetIdentity() const;

		///----------------------------------------------------------------------------------------------------
		/// GetLegacyIdentity:
		/// 	Returns a pointer to the parsed mumble identity data with the name truncated, for older addons.
		///----------------------------------------------------------------------------------------------------
		Mumble::Identity* GetLegacyIdentity() const;

		private:
		Engine::CDataLinkApi* DataLinkApi = nullptr;
		Engine::CEventApi*    EventApi    = nullptr;

		std::string           Name;
		Mumble::Data*         MumbleLink     = nullptr;
		Mumble::IdentityV2*   MumbleIdentity = nullptr;
		Mumble::Identity*     LegacyIdentity = nullptr;

		decltype(Mumble::Data::Identity) LastIdentityText{};

		///----------------------------------------------------------------------------------------------------
		/// OnAdvanceNotify:
		/// 	Parses the identity and notifies, when its text in the link changed.
		///----------------------------------------------------------------------------------------------------
		void OnAdvanceNotify() override;
	};
}
