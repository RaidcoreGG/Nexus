///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  About.cpp
/// Description  :  Contains the content of the about window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "About.h"

#include <shellapi.h>
#include <sstream>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/FontAwesome/IconsFontAwesome7Brands.h"
#include "imgui/imgui.h"

#include "Build/Remote.h"
#include "Host/GW2/Context.h"
#include "Resources/Resources.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	struct AboutLink_t
	{
		const char* Label;
		const char* URL;
	};

	static const AboutLink_t s_Links[] =
	{
		{ ICON_FA_DISCORD " Discord",    "https://discord.gg/raidcore" },
		{ ICON_FA_GLOBE   " raidcore.gg", "https://raidcore.gg"        },
		{ ICON_FA_GITHUB  " GitHub",      REMOTE_URL                   }
	};

	CAboutBox::CAboutBox()
	{
		this->Name           = "About";
		this->DisplayName    = Lang::Nav::About;
		this->IconGlyph      = ICON_FA_CIRCLE_INFO;
		this->IsAnchored     = true;
		this->IsHost         = true;
	}

	void CAboutBox::RenderContent()
	{
		if (this->IsInvalid)
		{
			this->IsInvalid = false;
		}

		static GW2::CSelfUpdater* selfupdater = GW2::CContext::GetContext()->GetSelfUpdater();

		this->RenderHeader();

		ImGui::Spacing();

		for (size_t i = 0; i < std::size(s_Links); i++)
		{
			if (i > 0) { ImGui::SameLine(); }

			if (ImGui::Button(s_Links[i].Label))
			{
				ShellExecuteA(0, 0, s_Links[i].URL, 0, 0, SW_SHOW);
			}
		}

		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
		ImGui::TextWrapped("%s", Lang::About::DiscordHint.Text());
		ImGui::PopStyleColor();

		SectionHeader(Lang::Nav::Changelog.Text());

		if (ImGui::BeginChild("Changelog", ImVec2(0.f, 0.f), true, ImGuiWindowFlags_AlwaysUseWindowPadding))
		{
			this->RenderChangelog(selfupdater->GetChangelog());
		}
		ImGui::EndChild();
	}

	void CAboutBox::RenderHeader()
	{
		static GW2::CContext* ctx = GW2::CContext::GetContext();

		ImFont* titleFont = ctx->GetUIContext()->GetFontDefaultBig();

		float titleHeight = titleFont ? titleFont->FontSize : ImGui::GetTextLineHeight();
		float lineHeight  = ImGui::GetTextLineHeightWithSpacing();
		float headerSize  = titleHeight + lineHeight * 2.f;

		if (!this->Tex_RaidcoreLogo)
		{
			this->Tex_RaidcoreLogo = ctx->GetTextureService()->GetOrCreate("RAIDCORE_LOGO", Resources::LogoRaidcore);
		}

		ImGui::Spacing();

		/* The tag is 128x110. */
		if (this->Tex_RaidcoreLogo)
		{
			ImGui::Image(this->Tex_RaidcoreLogo->Resource, ImVec2(headerSize * 128.f / 110.f, headerSize));
			ImGui::SameLine();
		}

		ImGui::BeginGroup();

		if (titleFont) { ImGui::PushFont(titleFont); }
		ImGui::TextUnformatted("Nexus");
		if (titleFont) { ImGui::PopFont(); }

		ImGui::TextDisabled("%s", ctx->GetVersion().string().c_str());
		ImGui::TextDisabled("%s", ctx->GetBuild());

		ImGui::EndGroup();
	}

	void CAboutBox::RenderChangelog(const std::string& aChangelog)
	{
		if (aChangelog.empty())
		{
			ImGui::TextDisabled("%s", Lang::Common::NothingHere.Text());
			return;
		}

		/* Headings, bullets and paragraphs, the parts of the changelog's markdown worth showing. */
		std::istringstream stream(aChangelog);
		std::string        line;

		while (std::getline(stream, line))
		{
			if (!line.empty() && line.back() == '\r') { line.pop_back(); }

			size_t start = line.find_first_not_of(" \t");

			if (start == std::string::npos)
			{
				ImGui::Spacing();
				continue;
			}

			std::string text = line.substr(start);

			if (text[0] == '#')
			{
				text.erase(0, text.find_first_not_of("# "));
				SectionHeader(text.c_str());
			}
			else if (text.rfind("- ", 0) == 0 || text.rfind("* ", 0) == 0)
			{
				ImGui::Bullet();
				ImGui::TextWrapped("%s", text.substr(2).c_str());
			}
			else
			{
				ImGui::TextWrapped("%s", text.c_str());
			}
		}
	}
}
