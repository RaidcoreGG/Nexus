///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AdvanceNotify.h
/// Description  :  Engine advance notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::Engine
{
	constexpr int32_t ADVANCE_PRIO_MUMBLE       = -200;
	constexpr int32_t ADVANCE_PRIO_NEXUSLINK    = -100;
	constexpr int32_t ADVANCE_PRIO_TEXTURES     = 0;
	constexpr int32_t ADVANCE_PRIO_LOCALIZATION = 100;
	constexpr int32_t ADVANCE_PRIO_FONTS        = 200;

	///----------------------------------------------------------------------------------------------------
	/// IAdvanceNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IAdvanceNotifyHandler : public Engine::INotifyHandler<IAdvanceNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnAdvanceNotify:
		/// 	Called once per frame on the render thread, before the frame is rendered.
		///----------------------------------------------------------------------------------------------------
		virtual void OnAdvanceNotify() = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IAdvanceNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IAdvanceNotifier : public Engine::INotifier<IAdvanceNotifyHandler>
	{
		protected:
		void NotifyAdvance()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("Advance/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnAdvanceNotify();
			}
		}
	};
}
