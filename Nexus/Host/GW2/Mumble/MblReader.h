///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MblReader.h
/// Description  :  Provides Mumble API events and extended data.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "Host/GW2/Mumble/Link/Mumble.h"

#include "Host/GW2/Addons/API/NexusLink.h"
#include "Engine/DataLink/DlApi.h"
#include "Engine/Events/EvtApi.h"
#include "Engine/Graphics/Renderer/RdrContext.h"
#include "Core/Logging/LogChannel.h"
#include "MblNotify.h"

namespace Raidcore::GW2
{
	constexpr const char* DL_MUMBLE_LINK             = "DL_MUMBLE_LINK";
	constexpr const char* DL_MUMBLE_LINK_IDENTITY    = "DL_MUMBLE_LINK_IDENTITY";
	constexpr const char* EV_MUMBLE_IDENTITY_UPDATED = "EV_MUMBLE_IDENTITY_UPDATED";

	///----------------------------------------------------------------------------------------------------
	/// CMumbleReader Class
	///----------------------------------------------------------------------------------------------------
	class CMumbleReader : public Core::ILogChannel, public IMumbleIdentityNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CMumbleReader(Engine::CDataLinkApi* aDataLink, Engine::CEventApi* aEventApi, Engine::Graphics::RenderContext_t* aRenderContext);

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
		/// GetMumbleData:
		/// 	Returns a pointer to the mumble link data.
		///----------------------------------------------------------------------------------------------------
		Mumble::Data* GetMumbleData() const;

		///----------------------------------------------------------------------------------------------------
		/// GetMumbleIdentity:
		/// 	Returns a pointer to the parsed mumble identity data.
		///----------------------------------------------------------------------------------------------------
		Mumble::Identity* GetMumbleIdentity() const;

		///----------------------------------------------------------------------------------------------------
		/// GetNexusLink:
		/// 	Returns a pointer to the nexus link data.
		///----------------------------------------------------------------------------------------------------
		NexusLinkData_t* GetNexusLink() const;

		private:
		Engine::CDataLinkApi*     DataLinkApi            = nullptr;
		Engine::CEventApi*        EventApi               = nullptr;
		Engine::Graphics::RenderContext_t* RenderContext = nullptr;

		std::string       Name;
		Mumble::Data*     MumbleLink             = nullptr;
		Mumble::Identity* MumbleIdentity         = nullptr;
		NexusLinkData_t*  NexusLink              = nullptr;

		unsigned          PreviousTick           = 0;
		Mumble::Vector3   PreviousAvatarPosition = {};
		Mumble::Vector3   PreviousCameraFront    = {};
		Mumble::Identity  PreviousIdentity       = Mumble::Identity{};
		long long         PreviousFrameCounter   = 0;

		///----------------------------------------------------------------------------------------------------
		/// AdvanceIdentity:
		/// 	Thread function to parse the mumble identity.
		///----------------------------------------------------------------------------------------------------
		void AdvanceIdentity();

		///----------------------------------------------------------------------------------------------------
		/// AdvanceDerived:
		/// 	Thread function to update derived states.
		///----------------------------------------------------------------------------------------------------
		void AdvanceDerived();
	};
}
