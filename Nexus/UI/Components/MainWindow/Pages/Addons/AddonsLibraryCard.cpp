///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsLibraryCard.cpp
/// Description  :  Library cards and the primary action of an addon.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addons.h"

#include <format>
#include <shellapi.h>
#include <unordered_set>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"

#include "AddonsCommon.h"
#include "Core/Basics/Str.h"
#include "CtlAddonToggle.h"
#include "Host/GW2/Addons/Library/LibAddon.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Addons/Library/LibManager.h"
#include "UI/Services/Fonts/FontManager.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Components/Modals/LoadConfirmationModal.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	/* The primary action of an addon: load/unload when installed, install when in the library. */
	void CAddonsPage::RenderPrimaryAction(AddonListing_t& aAddonData, float aWidth)
	{
		GW2::CLibraryMgr* libmgr = this->Library;

		if (aAddonData.Addon)
		{
			/* The loader refuses these until the file changes, a load button would do nothing. */
			GW2::ELoadError loadError = aAddonData.Addon->GetLoadError();

			if (!aAddonData.Addon->SupportsLoading() || aAddonData.IsDuplicate
				|| loadError == GW2::ELoadError::MissingRequirements || loadError == GW2::ELoadError::WrongAPI)
			{
				return;
			}

			if (ImGui::Button(AddonToggleCtl::GetButtonText(aAddonData.Addon).c_str(), ImVec2(aWidth, 0)))
			{
				/* Prompt if true, otherwise it already toggled now. */
				if (AddonToggleCtl::Toggle(aAddonData.Addon, this->ConfigMgr))
				{
					this->Modals.Load->Open(aAddonData.Addon->GetConfig(), aAddonData.GetName(), aAddonData.Addon->GetLocation(), [this](UI::EModalResult aResult)
					{
						if (aResult == UI::EModalResult::OK) { this->IsStale = true; }
					});
				}
			}
			AddonToggleCtl::Tooltip(aAddonData.Addon);
		}
		else if (aAddonData.HasLibDef)
		{
			if (libmgr->IsInstalling(aAddonData.GetSig()))
			{
				ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * 0.5f);
				ImGui::Button(Lang::Library::Installing.Text(), ImVec2(aWidth, 0));
				ImGui::PopStyleVar();
			}
			else if (ImGui::Button(Lang::Library::Install.Text(), ImVec2(aWidth, 0)))
			{
				this->RequestInstall(aAddonData.LibraryDef);
			}
		}
	}

	void CAddonsPage::RenderLibraryCard(AddonListing_t& aAddonData, float aWidth)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		ImFont* titleFont = this->FontManager->GetFont("FONT_DEFAULT_BIG");

		const GW2::LibraryAddon_t& lib = aAddonData.LibraryDef;

		float titleHeight = titleFont ? titleFont->FontSize : ImGui::GetTextLineHeight();
		float cardHeight  = style.WindowPadding.y * 2 + titleHeight + style.ItemSpacing.y + ImGui::GetFrameHeight() + style.ItemSpacing.y + ImGui::GetTextLineHeightWithSpacing() * 2;

		ImVec2 start = ImGui::GetCursorPos();

		/* Above or below the visible space. */
		if (start.y + cardHeight < ImGui::GetScrollY() || start.y > ImGui::GetScrollY() + ImGui::GetWindowHeight())
		{
			ImGui::Dummy(ImVec2(aWidth, cardHeight));
			return;
		}

		std::string id = aAddonData.GetUniqueID();

		if (ImGui::BeginChild(("Card_" + id).c_str(), ImVec2(aWidth, cardHeight), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))
		{
			float btnWidth = GetButtonWidth();
			float actionsX = ImGui::GetWindowContentRegionMax().x - btnWidth;

			/* The classification column has the same width on every card, so all cards wrap and line up the same. */
			float badgeColWidth = 0.f;

			for (const ClassificationBadge_t& badge : GetClassificationBadges())
			{
				badgeColWidth = (std::max)(badgeColWidth, CalcBadgeSize(badge.Icon, badge.Label->Text()).x);
			}

			float badgesX = actionsX - style.ItemSpacing.x - badgeColWidth;
			float textEnd = badgesX - style.ItemSpacing.x;

			ImGui::PushClipRect(ImGui::GetWindowPos(), ImVec2(ImGui::GetWindowPos().x + textEnd, ImGui::GetWindowPos().y + cardHeight), true);

			/* Name, the addon it extends and latest version. */
			float titleY = ImGui::GetCursorPosY();
			if (titleFont) { ImGui::PushFont(titleFont); }
			ImGui::TextUnformatted(lib.Name.c_str());
			if (titleFont) { ImGui::PopFont(); }

			std::string parent = this->GetParentName(aAddonData);

			if (!parent.empty())
			{
				std::string label = FormatText(Lang::Library::BadgeExtends, parent);

				ImGui::SameLine();
				ImGui::SetCursorPosY(titleY + (titleHeight - CalcBadgeSize(ICON_FA_PUZZLE_PIECE, label.c_str()).y) / 2.f);
				Badge(ICON_FA_PUZZLE_PIECE, label.c_str(), EBadgeStyle::Neutral);
			}

			const std::string& version = lib.HasRelease ? lib.LatestRelease.Version : "";

			if (!version.empty())
			{
				ImGui::SameLine();
				ImGui::SetCursorPosY(titleY + titleHeight - ImGui::GetTextLineHeight());
				ImGui::TextDisabled("%s", version.c_str());
			}

			/* Author, downloads and last update. */
			std::string meta = lib.Author;

			if (lib.DownloadCount > 0)
			{
				meta += "    " ICON_FA_DOWNLOAD " " + FormatCount(lib.DownloadCount);
			}

			if (lib.LastUpdated > 0)
			{
				meta += "    " ICON_FA_CLOCK " " + FormatAgo(lib.LastUpdated);
			}

			ImGui::SetCursorPosY(style.WindowPadding.y + titleHeight + style.ItemSpacing.y + (ImGui::GetFrameHeight() - ImGui::GetTextLineHeight()) / 2);
			ImGui::TextDisabled("%s", meta.c_str());

			/* Description, cut off by the card. */
			ImGui::SetCursorPosY(style.WindowPadding.y + titleHeight + style.ItemSpacing.y + ImGui::GetFrameHeight() + style.ItemSpacing.y);
			ImGui::PushTextWrapPos(textEnd);
			ImGui::TextWrapped("%s", lib.Description.c_str());
			ImGui::PopTextWrapPos();

			ImGui::PopClipRect();

			/* Classifications, stacked and centered in the card like the actions. */
			std::vector<const ClassificationBadge_t*> badges;

			for (const ClassificationBadge_t& badge : GetClassificationBadges())
			{
				if (lib.HasClassification(badge.Flag)) { badges.push_back(&badge); }
			}

			if (!badges.empty())
			{
				float badgeHeight = CalcBadgeSize(nullptr, "").y;
				float badgeStep   = badgeHeight + style.ItemSpacing.y;
				float badgeY      = (cardHeight - (badgeStep * badges.size() - style.ItemSpacing.y)) / 2.f;

				for (const ClassificationBadge_t* badge : badges)
				{
					ImGui::SetCursorPos(ImVec2(badgesX, badgeY));
					ImVec2 min = ImGui::GetCursorScreenPos();

					ImGui::InvisibleButton(badge->Label->Text(), ImVec2(badgeColWidth, badgeHeight));
					DrawBadge(min, ImVec2(min.x + badgeColWidth, min.y + badgeHeight), badge->Icon, badge->Label->Text(), EBadgeStyle::Important);
					ImGui::TooltipGeneric("%s\n%s", badge->Hint->Text(), Lang::Library::PolicyHint.Text());

					if (ImGui::IsItemClicked())
					{
						ShellExecuteA(0, 0, ADDON_POLICY_URL, 0, 0, SW_SHOW);
					}

					badgeY += badgeStep;
				}
			}

			/* Actions, centered as one stack in the card, so every card has them at the same place. */
			std::string moreInfoURL = !lib.PageURL.empty() ? lib.PageURL : lib.DownloadURL;
			bool        hasMoreInfo = !moreInfoURL.empty();

			float btnStep     = ImGui::GetFrameHeight() + style.ItemSpacing.y;
			float stackHeight = hasMoreInfo ? btnStep + ImGui::GetFrameHeight() : ImGui::GetFrameHeight();
			float stackY      = (cardHeight - stackHeight) / 2.f;

			ImGui::SetCursorPos(ImVec2(actionsX, stackY));
			this->RenderPrimaryAction(aAddonData, btnWidth);

			std::string requiredDeps = this->GetRequiredDependencies(lib);

			if (!requiredDeps.empty())
			{
				ImGui::TooltipGeneric("%s", requiredDeps.c_str());
			}

			if (hasMoreInfo)
			{
				ImGui::SetCursorPos(ImVec2(actionsX, stackY + btnStep));
				if (ImGui::Button(Lang::Library::MoreInfo.Text(), ImVec2(btnWidth, 0)))
				{
					ShellExecuteA(0, 0, moreInfoURL.c_str(), 0, 0, SW_SHOW);
				}
			}
		}
		ImGui::EndChild();
	}
}
