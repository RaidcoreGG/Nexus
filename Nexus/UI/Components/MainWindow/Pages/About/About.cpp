///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  About.cpp
/// Description  :  Contains the content of the about window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "About.h"

#include <functional>
#include <shellapi.h>
#include <span>
#include <sstream>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/FontAwesome/IconsFontAwesome7Brands.h"
#include "imgui/imgui.h"

#include "Build/Remote.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "Host/GW2/Updater/Updater.h"
#include "UI/Services/Fonts/FontManager.h"
#include "UI/Services/Localization/LoclText.h"
#include "Resources/Resources.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	struct AboutLink_t
	{
		const char* Glyph;
		const char* Name;  /* Shown with the glyph if ShowName is set, otherwise the tooltip. */
		const char* URL;
		bool        ShowName = false;
		CText       Label    = {}; /* Replaces the name when set. */
	};

	static const AboutLink_t s_Links[] =
	{
		{ ICON_FA_DISCORD,   "Discord",     "https://discord.gg/raidcore",          true                            },
		{ ICON_FA_GLOBE,     "raidcore.gg", "https://raidcore.gg",                  true                            },
		{ ICON_FA_GITHUB,    "GitHub",      REMOTE_URL,                             true, Lang::About::StarOnGitHub },
		{ ICON_FA_YOUTUBE,   "YouTube",     "https://youtube.com/@RaidcoreGG"                                       },
		{ ICON_FA_TWITCH,    "Twitch",      "https://twitch.tv/RaidcoreGG"                                          },
		{ ICON_FA_BLUESKY,   "Bluesky",     "https://bsky.app/profile/raidcore.gg"                                  },
		{ ICON_FA_X_TWITTER, "X",           "https://twitter.com/RaidcoreGG"                                        }
	};

	/* Own child per page, so each page keeps its own scroll position. */
	static void RenderScrollPage(const char* aId, const std::function<void()>& aContent)
	{
		if (ImGui::BeginChild(aId, ImVec2(0.f, 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			aContent();
		}
		ImGui::EndChild();
	}

	CAboutPage::CAboutPage(
		const Core::Version_t&            aVersion,
		const char*                       aBuild,
		Engine::Graphics::CTextureLoader* aTextureService,
		GW2::CUpdater*                    aSelfUpdater,
		UI::CFontManager*                 aFontManager
	)
	{
		this->Version        = aVersion;
		this->Build          = aBuild;
		this->TextureService = aTextureService;
		this->SelfUpdater    = aSelfUpdater;
		this->FontManager    = aFontManager;

		this->Title     = Lang::Nav::About;
		this->IconGlyph = ICON_FA_CIRCLE_INFO;

		this->Pages.AddPage(ICON_FA_CLOCK_ROTATE_LEFT, Lang::Nav::Changelog, [this]()
		{
			RenderScrollPage("Changelog", [this]() { this->RenderChangelog(this->SelfUpdater->GetChangelog()); });
		});
		this->Pages.AddPage(ICON_FA_SCALE_BALANCED, Lang::About::ThirdPartyNotices, [this]()
		{
			RenderScrollPage("ThirdPartyNotices", [this]() { this->RenderThirdPartyNotices(); });
		});
	}

	void CAboutPage::Render()
	{
		this->RenderHeader();

		ImGui::Spacing();

		this->RenderLinks();

		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
		ImGui::TextWrapped("%s", Lang::About::DiscordHint.Text());
		ImGui::PopStyleColor();

		ImGui::Separator();

		this->Pages.Render();
	}

	void CAboutPage::RenderHeader()
	{
		ImFont* titleFont = this->FontManager->GetFont("FONT_DEFAULT_BIG");

		float titleHeight = titleFont ? titleFont->FontSize : ImGui::GetTextLineHeight();
		float lineHeight  = ImGui::GetTextLineHeightWithSpacing();
		float headerSize  = titleHeight + lineHeight * 2.f;

		if (!this->Tex_RaidcoreLogo)
		{
			this->Tex_RaidcoreLogo = this->TextureService->GetOrCreate("RAIDCORE_LOGO", Resources::LogoRaidcore);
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

		ImGui::TextDisabled("%s", this->Version.string().c_str());
		ImGui::TextDisabled("%s", this->Build);

		ImGui::EndGroup();
	}

	void CAboutPage::RenderLinks()
	{
		const ImGuiStyle& style = ImGui::GetStyle();
		float maxX = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;

		for (size_t i = 0; i < std::size(s_Links); i++)
		{
			const AboutLink_t& link = s_Links[i];

			std::string label;
			if (link.ShowName)
			{
				label = link.Glyph;
				label.append(" ");
				label.append(link.Label.IsEmpty() ? link.Name : link.Label.Text());
			}

			/* Glyph-only buttons are at least square; brand glyphs can be wider than the frame height. */
			float width = ImGui::CalcTextSize(link.ShowName ? label.c_str() : link.Glyph).x + style.FramePadding.x * 2.f;
			if (!link.ShowName && width < ImGui::GetFrameHeight())
			{
				width = ImGui::GetFrameHeight();
			}

			if (i > 0)
			{
				if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + width <= maxX)
				{
					ImGui::SameLine();
				}
			}

			bool isClicked = link.ShowName
				? ImGui::Button(label.c_str())
				: ImGui::Button(link.Glyph, ImVec2(width, 0.f));

			if (!link.ShowName && ImGui::IsItemHovered())
			{
				ImGui::SetTooltip("%s", link.Name);
			}

			if (isClicked)
			{
				ShellExecuteA(0, 0, link.URL, 0, 0, SW_SHOW);
			}
		}
	}

	void CAboutPage::RenderChangelog(const std::string& aChangelog)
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

	void CAboutPage::RenderThirdPartyNotices()
	{
		if (this->ThirdPartyNotices.empty())
		{
			std::span<const uint8_t> bytes = Resources::ThirdPartyNotices.GetBytes();
			std::string_view notices(reinterpret_cast<const char*>(bytes.data()), bytes.size());

			while (!notices.empty())
			{
				size_t end = notices.find('\n');
				std::string_view line = notices.substr(0, end);
				if (line.ends_with('\r')) { line.remove_suffix(1); }

				this->ThirdPartyNotices.push_back(line);
				notices.remove_prefix(end == std::string_view::npos ? notices.size() : end + 1);
			}
		}

		if (this->ThirdPartyNotices.empty())
		{
			ImGui::TextDisabled("%s", Lang::Common::NothingHere.Text());
			return;
		}

		/* One item per line: wrapped text emits vertices for every glyph above the view, the whole text overflows 16-bit indices. */
		ImGui::PushTextWrapPos(0.f);
		for (std::string_view line : this->ThirdPartyNotices)
		{
			ImGui::TextUnformatted(line.data(), line.data() + line.size());
		}
		ImGui::PopTextWrapPos();
	}
}
