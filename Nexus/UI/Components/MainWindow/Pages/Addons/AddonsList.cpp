///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsList.cpp
/// Description  :  List of the installed addons to select from.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addons.h"

#include <array>
#include <format>
#include <shellapi.h>
#include <unordered_set>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"
#include "imgui/imgui_internal.h"

#include "AddonsCommon.h"
#include "Core/Basics/Str.h"
#include "CtlAddonToggle.h"
#include "Host/GW2/Addons/Library/LibAddon.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "UI/Services/Localization/LoclText.h"
#include "Host/GW2/Index/Index.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	void CAddonsPage::RenderSideList()
	{
		GW2::CConfigMgr* cfgmgr = this->ConfigMgr;

		ImGuiStyle& style = ImGui::GetStyle();

		float lineHeight = ImGui::GetTextLineHeight();
		float rowHeight  = lineHeight + style.FramePadding.y * 2.f + style.ItemSpacing.y;
		float barWidth   = ImGui::GetFontSize() * 0.2f;
		float glyphWidth = ImGui::GetFontSize() * 1.1f; /* Icon fonts are fixed width, see the icon fallback style. */
		float pinSize    = ImGui::GetFrameHeight();

		ImDrawList* drawList = ImGui::GetWindowDrawList();

		struct Indicator_t
		{
			bool        IsShown;
			uint32_t    Color;
			const char* Glyph;
			std::string Tooltip;
		};

		constexpr size_t INDICATOR_TYPES = 5;

		auto getIndicators = [&](const AddonListing_t& aListing)
		{
			GW2::CAddon* addon = aListing.Addon;

			bool isPendingRestart = AddonToggleCtl::IsPendingRestart(addon);

			Indicator_t locked = isPendingRestart
				? Indicator_t{ true, RC_WARNING, ICON_FA_CLOCK_ROTATE_LEFT, AddonToggleCtl::IsEnabled(addon)
					? Lang::Addons::LoadDeferredHint.Text()
					: Lang::Addons::DisableDeferredHint.Text() }
				: Indicator_t{ addon->IsStateLocked(), RC_TEXT_MUTED, ICON_FA_LOCK, Lang::Addons::LockedStateRestart.Text() };

			return std::array<Indicator_t, INDICATOR_TYPES>
			{
				Indicator_t{ addon->GetLoadError() != GW2::ELoadError::None && !aListing.IsDuplicate, RC_ERROR,   ICON_FA_CIRCLE_EXCLAMATION,   GetLoadErrorText(addon)            },
				Indicator_t{ addon->IsUpdateAvailable(),                                         RC_SUCCESS, ICON_FA_DOWNLOAD,             Lang::Library::BadgeUpdate.Text()  },
				Indicator_t{ !aListing.HasLibDef && this->HasLibrary && addon->SupportsLoading(), RC_WARNING, ICON_FA_TRIANGLE_EXCLAMATION, Lang::Library::Unclassified.Text() },
				Indicator_t{ aListing.IsDuplicate,                                                RC_ERROR,   ICON_FA_CLONE,                Lang::Addons::DuplicateHint.Text() },
				locked
			};
		};

		/* Each type of indicator that any row shows gets its own column, so the same icon lines up across rows. */
		std::array<int, INDICATOR_TYPES> indicatorColumn{};
		indicatorColumn.fill(-1);
		int indicatorColumns = 0;

		for (const AddonListing_t& listing : this->Addons)
		{
			std::array<Indicator_t, INDICATOR_TYPES> indicators = getIndicators(listing);

			for (size_t i = 0; i < INDICATOR_TYPES; i++)
			{
				if (indicators[i].IsShown) { indicatorColumn[i] = 0; }
			}
		}

		for (int& column : indicatorColumn)
		{
			if (column == 0) { column = indicatorColumns++; }
		}

		for (AddonListing_t& listing : this->Addons)
		{
			std::string    id     = listing.GetUniqueID();
			GW2::CAddon*   addon  = listing.Addon;
			GW2::Config_t* config = addon->GetConfig();

			ImGui::PushID(id.c_str());

			ImVec2 rowMin = ImGui::GetCursorScreenPos();
			float  width  = ImGui::GetContentRegionAvail().x;
			ImVec2 rowMax = ImVec2(rowMin.x + width, rowMin.y + rowHeight);

			/* Overlap mode, else the row takes the press before the pin drawn on top of it. */
			if (ImGui::InvisibleButton("##Row", ImVec2(width, rowHeight), ImGuiButtonFlags_AllowItemOverlap))
			{
				this->SelectedID = id;
			}
			ImGui::SetItemAllowOverlap();

			bool isHovered    = ImGui::IsItemHovered();
			/* Also while the pin is held, else it would vanish on press and never complete the click. */
			bool isRowHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) && ImGui::IsMouseHoveringRect(rowMin, rowMax);

			if (ImGui::IsItemClicked(ImGuiMouseButton_Right))
			{
				this->AddonContextMenu.SetContent(listing);
			}

			ImVec2 resume = ImGui::GetCursorPos();

			SelectionFrame(rowMin, rowMax, this->SelectedID == id, isHovered);

			/* Status strip: loaded, disabled until update, not loaded. */
			ENexusColor status = ENexusColor::AddonNotLoaded;

			if (addon->IsLoaded())               { status = ENexusColor::AddonLoaded; }
			else if (addon->IsVersionDisabled()) { status = ENexusColor::AddonDisabled; }

			ImU32 statusCol = ImGui::GetColorU32(GetNexusColor(status));

			drawList->AddRectFilled(rowMin, ImVec2(rowMin.x + barWidth, rowMax.y), statusCol, style.FrameRounding, ImDrawCornerFlags_Left);

			if (addon->IsVersionDisabled() && isHovered)
			{
				ImGui::SetTooltip("%s", Lang::Addons::DisabledUntilUpdateHint.Text());
			}

			/* Pin column at the end, only shown when pinned or on hover. Drawn after the row so it takes the click. */
			float pinX = rowMax.x - pinSize - style.FramePadding.x;

			if (config && (config->IsFavorite || isRowHovered))
			{
				ImGui::SetCursorScreenPos(ImVec2(pinX, rowMin.y + (rowHeight - pinSize) / 2.f));
				if (GlyphButton(ICON_FA_THUMBTACK, Lang::Library::Favorite.Text(), config->IsFavorite, config->IsFavorite ? 0.f : PIN_UNPINNED_ANGLE))
				{
					config->IsFavorite = !config->IsFavorite;
					cfgmgr->SaveConfigs();
					this->IsStale = true;
				}
			}

			/* Indicator column in front, after the status strip. */
			float indicatorX = rowMin.x + barWidth + style.FramePadding.x * 2.f;

			std::array<Indicator_t, INDICATOR_TYPES> indicators = getIndicators(listing);

			for (size_t i = 0; i < INDICATOR_TYPES; i++)
			{
				const Indicator_t& indicator = indicators[i];

				if (!indicator.IsShown) { continue; }

				ImVec2 pos = ImVec2(indicatorX + glyphWidth * indicatorColumn[i], rowMin.y + (rowHeight - lineHeight) / 2.f);
				drawList->AddText(pos, ImGui::ColorConvertFloat4ToU32(PaletteColor(indicator.Color)), indicator.Glyph);

				/* By rect: the row owns the hover. */
				if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + glyphWidth, pos.y + lineHeight)))
				{
					ImGui::SetTooltip("%s", indicator.Tooltip.c_str());
				}
			}

			/* Name, clipped before the pin. */
			float textX = rowMin.x + barWidth + style.FramePadding.x * 2.f;

			if (indicatorColumns > 0)
			{
				textX += glyphWidth * indicatorColumns + style.ItemSpacing.x;
			}

			float textY = rowMin.y + (rowHeight - lineHeight) / 2.f;

			drawList->PushClipRect(rowMin, ImVec2(pinX - style.ItemSpacing.x, rowMax.y), true);
			drawList->AddText(ImVec2(textX, textY), ImGui::GetColorU32(ImGuiCol_Text), listing.GetName().c_str());
			drawList->PopClipRect();

			ImGui::SetCursorPos(resume);

			ImGui::PopID();
		}

		if (this->Addons.empty())
		{
			ImGui::TextDisabled("%s", Lang::Addons::NoMatches.Text());
		}
	}

	AddonListing_t* CAddonsPage::FindSelected()
	{
		for (AddonListing_t& listing : this->Addons)
		{
			if (listing.GetUniqueID() == this->SelectedID)
			{
				return &listing;
			}
		}

		return nullptr;
	}
}
