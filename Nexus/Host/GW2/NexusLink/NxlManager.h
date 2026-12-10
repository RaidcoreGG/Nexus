///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  NxlManager.h
/// Description  :  Contains the NexusLink manager.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <chrono>

#include "Engine/DataLink/DlApi.h"
#include "Engine/Runtime/AdvanceNotify.h"
#include "Host/GW2/Addons/API/NexusLink.h"
#include "Host/GW2/Mumble/MblReader.h"

namespace Raidcore::GW2
{
	/* The game does not update the link every frame. */
	constexpr std::chrono::milliseconds NEXUSLINK_DERIVED_INTERVAL{ 100 };

	///----------------------------------------------------------------------------------------------------
	/// CNexusLinkMgr Class
	/// 	Shares the NexusLink and derives its game state from the MumbleLink on the engine advance.
	///----------------------------------------------------------------------------------------------------
	class CNexusLinkMgr : public Engine::IAdvanceNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CNexusLinkMgr(Engine::CDataLinkApi* aDataLink, CMumbleReader* aMumbleReader);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CNexusLinkMgr();

		///----------------------------------------------------------------------------------------------------
		/// GetNexusLink:
		/// 	Returns a pointer to the nexus link data.
		///----------------------------------------------------------------------------------------------------
		NexusLinkData_t* GetNexusLink() const;

		private:
		Mumble::Data*    MumbleLink             = nullptr;
		NexusLinkData_t* NexusLink              = nullptr;

		unsigned         PreviousTick           = 0;
		Mumble::Vector3  PreviousAvatarPosition = {};
		Mumble::Vector3  PreviousCameraFront    = {};

		std::chrono::steady_clock::time_point NextDerive{};

		///----------------------------------------------------------------------------------------------------
		/// OnAdvanceNotify:
		/// 	Derives the game state, at most every NEXUSLINK_DERIVED_INTERVAL.
		///----------------------------------------------------------------------------------------------------
		void OnAdvanceNotify() override;
	};
}
