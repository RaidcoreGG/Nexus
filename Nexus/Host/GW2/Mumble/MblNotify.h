///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  MblNotify.h
/// Description  :  Mumble identity notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Host/GW2/Mumble/Link/Mumble.h"

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::GW2
{
	constexpr int32_t MUMBLEIDENTITY_PRIO_SCALING = 0;
	constexpr int32_t MUMBLEIDENTITY_PRIO_UI      = 100;

	///----------------------------------------------------------------------------------------------------
	/// IMumbleIdentityNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IMumbleIdentityNotifyHandler : public Engine::INotifyHandler<IMumbleIdentityNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnMumbleIdentityNotify:
		/// 	Called on the render thread after the identity changed.
		///----------------------------------------------------------------------------------------------------
		virtual void OnMumbleIdentityNotify(const Mumble::IdentityV2& aIdentity) = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IMumbleIdentityNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IMumbleIdentityNotifier : public Engine::INotifier<IMumbleIdentityNotifyHandler>
	{
		protected:
		void NotifyMumbleIdentity(const Mumble::IdentityV2& aIdentity)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("MumbleIdentity/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnMumbleIdentityNotify(aIdentity);
			}
		}
	};
}
