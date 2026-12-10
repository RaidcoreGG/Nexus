///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameFonts.h
/// Description  :  The Guild Wars 2 fonts, sized to the game's UI scale and published through NexusLink.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>

#include "Host/GW2/Mumble/MblNotify.h"
#include "UI/Services/Fonts/FontNotify.h"
#include "UI/Services/Fonts/FontSet.h"

namespace Raidcore::Engine
{
	class CDataLinkApi;
}

namespace Raidcore::UI
{
	class CFontManager;

	///----------------------------------------------------------------------------------------------------
	/// CGameFonts Class
	///----------------------------------------------------------------------------------------------------
	class CGameFonts
		: public UI::IFontSet
		, public GW2::IMumbleIdentityNotifyHandler
		, public UI::IFontUpdateNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CGameFonts(Engine::CDataLinkApi* aDataLink, UI::CFontManager* aFontManager);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CGameFonts();

		///----------------------------------------------------------------------------------------------------
		/// Load:
		/// 	Registers Menomonia, Menomonia big and Fira Sans at the game's UI scale, each with the user font
		/// 	merged in.
		///----------------------------------------------------------------------------------------------------
		void Load(const std::filesystem::path& aUserFont) override;

		///----------------------------------------------------------------------------------------------------
		/// OnMumbleIdentityNotify:
		/// 	Resizes the fonts when the game UI size changed. NexusLink keeps the previous fonts until the
		/// 	resized ones are built.
		///----------------------------------------------------------------------------------------------------
		void OnMumbleIdentityNotify(const Mumble::IdentityV2& aIdentity) override;

		///----------------------------------------------------------------------------------------------------
		/// OnFontUpdateNotify:
		/// 	Publishes the fonts through NexusLink.
		///----------------------------------------------------------------------------------------------------
		void OnFontUpdateNotify(const char* aIdentifier, ImFont* aFont) override;

		private:
		Engine::CDataLinkApi* DataLink    = nullptr;
		UI::CFontManager*     FontManager = nullptr;

		///----------------------------------------------------------------------------------------------------
		/// GetSizes:
		/// 	Returns the sizes of Menomonia, Menomonia big and Fira Sans at the game's UI scale.
		///----------------------------------------------------------------------------------------------------
		const float* GetSizes() const;
	};
}
