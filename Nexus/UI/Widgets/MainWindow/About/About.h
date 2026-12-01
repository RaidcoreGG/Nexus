///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  About.h
/// Description  :  Contains the content of the about window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "UI/Controls/CtlSubWindow.h"
#include "UI/Textures/TxTexture.h"

namespace Raidcore::UI
{
	class CAboutBox : public UI::ISubWindow
	{
		public:
		CAboutBox();
		void RenderContent() override;

		private:
		Texture_t* Tex_RaidcoreLogo = nullptr;

		///----------------------------------------------------------------------------------------------------
		/// RenderHeader:
		/// 	Renders the Raidcore tag, the name, version and build.
		///----------------------------------------------------------------------------------------------------
		void RenderHeader();

		///----------------------------------------------------------------------------------------------------
		/// RenderChangelog:
		/// 	Renders the changelog with its headings and bullets.
		///----------------------------------------------------------------------------------------------------
		void RenderChangelog(const std::string& aChangelog);
	};
}
