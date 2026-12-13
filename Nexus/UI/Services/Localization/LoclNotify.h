///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LoclNotify.h
/// Description  :  Game language notification.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// IGameLanguageNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IGameLanguageNotifyHandler : public Engine::INotifyHandler<IGameLanguageNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnGameLanguageNotify:
		/// 	An external source reports the game language, as a locale identifier (e.g. "en").
		///----------------------------------------------------------------------------------------------------
		virtual void OnGameLanguageNotify(const char* aLanguage) = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// IGameLanguageNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IGameLanguageNotifier : public Engine::INotifier<IGameLanguageNotifyHandler>
	{
		protected:
		void NotifyGameLanguage(const char* aLanguage)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("GameLanguage/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnGameLanguageNotify(aLanguage);
			}
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// ILanguageUpdateNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class ILanguageUpdateNotifyHandler : public Engine::INotifyHandler<ILanguageUpdateNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnLanguageUpdateNotify:
		/// 	Called on the render thread after the active texts changed (language switch or new translations).
		///----------------------------------------------------------------------------------------------------
		virtual void OnLanguageUpdateNotify() = 0;
	};

	///----------------------------------------------------------------------------------------------------
	/// ILanguageUpdateNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class ILanguageUpdateNotifier : public Engine::INotifier<ILanguageUpdateNotifyHandler>
	{
		protected:
		void NotifyLanguageUpdate()
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("LanguageUpdate/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnLanguageUpdateNotify();
			}
		}
	};
}
