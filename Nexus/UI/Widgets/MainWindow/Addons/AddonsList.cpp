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
#include "Host/GW2/Context.h"
#include "Host/GW2/Index/Index.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	void CAddonsWindow::RenderSideList()
	{
		static GW2::CConfigMgr* cfgmgr = GW2::CContext::GetContext()->GetCfgMgr();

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
			const char* Tooltip;
		};

		auto getIndicators = [&](const AddonListing_t& aListing)
		{
			GW2::CAddon* addon = aListing.Addon;

			return std::array<Indicator_t, 3>
			{
				Indicator_t{ addon->IsUpdateAvailable(),                                         RC_SUCCESS, ICON_FA_DOWNLOAD,             Lang::Library::BadgeUpdate.Text()  },
				Indicator_t{ !aListing.HasLibDef && this->HasLibrary && addon->SupportsLoading(), RC_WARNING, ICON_FA_TRIANGLE_EXCLAMATION, Lang::Library::Unclassified.Text() },
				Indicator_t{ aListing.IsDuplicate,                                                RC_ERROR,   ICON_FA_CLONE,                Lang::Addons::DuplicateHint.Text() }
			};
		};

		/* The indicator column is as wide as the most indicators of any row, so the names line up. */
		int indicatorColumns = 0;

		for (const AddonListing_t& listing : this->Addons)
		{
			int amt = 0;

			for (const Indicator_t& indicator : getIndicators(listing))
			{
				amt += indicator.IsShown ? 1 : 0;
			}

			indicatorColumns = (std::max)(indicatorColumns, amt);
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
					this->Invalidate();
				}
			}

			/* Indicator column in front, after the status strip. */
			float indicatorX = rowMin.x + barWidth + style.FramePadding.x * 2.f;

			for (const Indicator_t& indicator : getIndicators(listing))
			{
				if (!indicator.IsShown) { continue; }

				ImVec2 pos = ImVec2(indicatorX, rowMin.y + (rowHeight - lineHeight) / 2.f);
				drawList->AddText(pos, ImGui::ColorConvertFloat4ToU32(PaletteColor(indicator.Color)), indicator.Glyph);

				/* By rect: the row owns the hover. */
				if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(pos, ImVec2(pos.x + glyphWidth, pos.y + lineHeight)))
				{
					ImGui::SetTooltip("%s", indicator.Tooltip);
				}

				indicatorX += glyphWidth;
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

	AddonListing_t* CAddonsWindow::FindSelected()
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
