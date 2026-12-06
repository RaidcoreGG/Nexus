///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RdrNotify.h
/// Description  :  Frame present and resize notifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::Engine::Graphics
{
	constexpr int32_t PRESENT_PRIO_WINDOW   = 0;
	constexpr int32_t PRESENT_PRIO_TEXTURES = 200;
	constexpr int32_t PRESENT_PRIO_UI       = 300;

	constexpr int32_t RESIZE_PRIO_UI        = 100;
	constexpr int32_t RESIZE_PRIO_SCALING   = 150;
	constexpr int32_t RESIZE_PRIO_WINDOW    = 200;

	///----------------------------------------------------------------------------------------------------
	/// IPresentNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IPresentNotifyHandler : public Engine::INotifyHandler<IPresentNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnPresentNotify:
		/// 	Called every frame, before the game presents it.
		///----------------------------------------------------------------------------------------------------
		virtual void OnPresentNotify() = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IPresentNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IPresentNotifier : public Engine::INotifier<IPresentNotifyHandler>
	{
		protected:
		void NotifyPresent()
		{
			for (const auto& entry : this->Subscribers())
			{
				entry.Subscriber->OnPresentNotify();
			}
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// IResizeNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IResizeNotifyHandler : public Engine::INotifyHandler<IResizeNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnResizeNotify:
		/// 	Called before the back buffers are resized.
		///----------------------------------------------------------------------------------------------------
		virtual void OnResizeNotify(uint32_t aWidth, uint32_t aHeight) = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IResizeNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IResizeNotifier : public Engine::INotifier<IResizeNotifyHandler>
	{
		protected:
		void NotifyResize(uint32_t aWidth, uint32_t aHeight)
		{
			for (const auto& entry : this->Subscribers())
			{
				entry.Subscriber->OnResizeNotify(aWidth, aHeight);
			}
		}
	};
}
