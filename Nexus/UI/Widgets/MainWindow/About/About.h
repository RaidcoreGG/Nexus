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

#include "UI/Controls/CtlPagedView.h"
#include "UI/Controls/CtlSubWindow.h"
#include "Engine/Graphics/Textures/TxTexture.h"

namespace Raidcore::UI
{
	class CAboutBox : public UI::ISubWindow
	{
		public:
		CAboutBox();
		void RenderContent() override;

		private:
		Engine::Graphics::Texture_t* Tex_RaidcoreLogo  = nullptr;
		CPagedView                   Pages{};
		std::string_view             ThirdPartyNotices = {};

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
