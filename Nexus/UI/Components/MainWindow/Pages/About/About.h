///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  About.h
/// Description  :  Contains the content of the about window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "Core/Versioning/Version.h"
#include "UI/Controls/CtlPagedView.h"
#include "UI/Controls/CtlPage.h"
#include "Engine/Graphics/Textures/TxTexture.h"

namespace Raidcore::Engine::Graphics
{
	class CTextureLoader;
}

namespace Raidcore::GW2
{
	class CUpdater;
}

namespace Raidcore::UI
{
	class CFontManager;

	class CAboutPage : public UI::IPage
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	aVersion and aBuild are shown in the header.
		///----------------------------------------------------------------------------------------------------
		CAboutPage(
			const Core::Version_t&            aVersion,
			const char*                       aBuild,
			Engine::Graphics::CTextureLoader* aTextureService,
			GW2::CUpdater*                    aSelfUpdater,
			UI::CFontManager*                 aFontManager
		);
		void Render() override;

		private:
		Core::Version_t                   Version        {};
		const char*                       Build          = nullptr;
		Engine::Graphics::CTextureLoader* TextureService = nullptr;
		GW2::CUpdater*                    SelfUpdater    = nullptr;
		UI::CFontManager*                 FontManager    = nullptr;
		Engine::Graphics::Texture_t* Tex_RaidcoreLogo  = nullptr;
		CPagedView                   Pages{};
		std::vector<std::string_view> ThirdPartyNotices = {};

		///----------------------------------------------------------------------------------------------------
		/// RenderHeader:
		/// 	Renders the Raidcore tag, the name, version and build.
		///----------------------------------------------------------------------------------------------------
		void RenderHeader();

		///----------------------------------------------------------------------------------------------------
		/// RenderLinks:
		/// 	Renders the social link buttons, wrapping to the next line when out of space.
		///----------------------------------------------------------------------------------------------------
		void RenderLinks();

		///----------------------------------------------------------------------------------------------------
		/// RenderChangelog:
		/// 	Renders the changelog with its headings and bullets.
		///----------------------------------------------------------------------------------------------------
		void RenderChangelog(const std::string& aChangelog);

		///----------------------------------------------------------------------------------------------------
		/// RenderThirdPartyNotices:
		/// 	Renders the embedded third-party notices.
		///----------------------------------------------------------------------------------------------------
		void RenderThirdPartyNotices();
	};
}
