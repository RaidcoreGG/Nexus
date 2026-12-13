///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  FontNotify.h
/// Description  :  Font and font atlas update notifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "imgui/imgui.h"

#include "Engine/Notifier/Notifier.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// EFontsUpdate Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EFontsUpdate
	{
		Atlases,     /* Upload the new atlases with CreateDeviceObjects. */
		DefaultAtlas /* io.Fonts was replaced, the renderer backend has to upload it again. */
	};

	///----------------------------------------------------------------------------------------------------
	/// IFontUpdateNotifyHandler Interface
	///----------------------------------------------------------------------------------------------------
	class IFontUpdateNotifyHandler : public Engine::INotifyHandler<IFontUpdateNotifyHandler>
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// OnFontUpdateNotify:
		/// 	Called on the render thread for every font whose pointer changed, for any font, including
		/// 	addon fonts. First with nullptr before the previous atlases are freed, then with the new font.
		///----------------------------------------------------------------------------------------------------
		virtual void OnFontUpdateNotify(const char* aIdentifier, ImFont* aFont) = 0;

		///----------------------------------------------------------------------------------------------------
		/// OnFontAtlasUpdateNotify:
		/// 	Called on the render thread after new atlases were swapped in and every font update was notified.
		///----------------------------------------------------------------------------------------------------
		virtual void OnFontAtlasUpdateNotify(EFontsUpdate aUpdate) {}
	};

	///----------------------------------------------------------------------------------------------------
	/// IFontUpdateNotifier Interface
	///----------------------------------------------------------------------------------------------------
	class IFontUpdateNotifier : public Engine::INotifier<IFontUpdateNotifyHandler>
	{
		protected:
		void NotifyFontUpdate(const char* aIdentifier, ImFont* aFont)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("FontUpdate/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnFontUpdateNotify(aIdentifier, aFont);
			}
		}

		void NotifyFontAtlasUpdate(EFontsUpdate aUpdate)
		{
			for (const auto& entry : this->Subscribers())
			{
				PROFILE_SCOPE("FontAtlasUpdate/" + Raidcore::Engine::Diagnostics::GetTypeName(*entry.Subscriber));
				entry.Subscriber->OnFontAtlasUpdateNotify(aUpdate);
			}
		}
	};
}
