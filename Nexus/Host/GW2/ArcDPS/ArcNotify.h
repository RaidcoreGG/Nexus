///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcNotify.h
/// Description  :  ArcDPS notifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::GW2::ArcDPS
{
	///----------------------------------------------------------------------------------------------------
	/// EReplay Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EReplay : uint32_t
	{
		AccountName,
		Self,
		Squad,
		Target
	};

	///----------------------------------------------------------------------------------------------------
	/// IReplayRequestNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IReplayRequestNotifyHandler : public Engine::INotifyHandler<IReplayRequestNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnReplayRequestNotify:
		/// 	An addon asks to raise the last known state again. Called while the event API is locked.
		///----------------------------------------------------------------------------------------------------
		virtual void OnReplayRequestNotify(EReplay aReplay) = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IReplayRequestNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IReplayRequestNotifier : public Engine::INotifier<IReplayRequestNotifyHandler>
	{
		protected:
		void NotifyReplayRequest(EReplay aReplay)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("ArcReplayRequest/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnReplayRequestNotify(aReplay);
			}
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// EArcStateNotify Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EArcStateNotify : uint32_t
	{
		Ready,   /* ArcDPS is loaded, scanned for extensions itself and accepts more. */
		Unloaded /* ArcDPS was unloaded, its extensions with it. */
	};

	///----------------------------------------------------------------------------------------------------
	/// IArcStateNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IArcStateNotifyHandler : public Engine::INotifyHandler<IArcStateNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnArcStateNotify:
		/// 	Ready is called on a Clockwork task, Unloaded on the thread of the ArcDPS addon.
		///----------------------------------------------------------------------------------------------------
		virtual void OnArcStateNotify(EArcStateNotify aState) = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IArcStateNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IArcStateNotifier : public Engine::INotifier<IArcStateNotifyHandler>
	{
		protected:
		void NotifyArcState(EArcStateNotify aState)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("ArcState/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnArcStateNotify(aState);
			}
		}
	};
}
