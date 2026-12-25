///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsLibraryFilters.cpp
/// Description  :  Filter panel of the library: categories and classifications.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addons.h"

#include <format>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlSegmented.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	/* A category as a row: checkbox, the category badge across the panel, count. Returns true when clicked. */
	static bool CategoryRow(const GW2::LibraryCategory_t& aCategory, int aCount, bool aIsShown)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float  width  = ImGui::GetContentRegionAvail().x;
		float  height = ImGui::GetFrameHeight();
		ImVec2 min    = ImGui::GetCursorScreenPos();
		ImVec2 max    = ImVec2(min.x + width, min.y + height);

		bool isClicked = ImGui::InvisibleButton(aCategory.Name.c_str(), ImVec2(width, height));
		bool isHovered = ImGui::IsItemHovered();

		SelectionFrame(min, max, false, isHovered);

		ImDrawList* drawList = ImGui::GetWindowDrawList();

		float textY = min.y + (height - ImGui::GetTextLineHeight()) / 2.f;

		float checkX = min.x + style.FramePadding.x;
		drawList->AddText(ImVec2(checkX, textY), ImGui::GetColorU32(aIsShown ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled), aIsShown ? ICON_FA_SQUARE_CHECK : ICON_FA_SQUARE);

		std::string count  = std::to_string(aCount);
		float       countX = max.x - style.FramePadding.x - ImGui::CalcTextSize(count.c_str()).x;
		drawList->AddText(ImVec2(countX, textY), ImGui::GetColorU32(ImGuiCol_TextDisabled), count.c_str());

		float  badgeHeight = CalcBadgeSize(nullptr, aCategory.Name.c_str()).y;
		ImVec2 badgeMin    = ImVec2(checkX + ImGui::GetFontSize() + style.ItemInnerSpacing.x, min.y + (height - badgeHeight) / 2.f);
		ImVec2 badgeMax    = ImVec2(countX - style.ItemInnerSpacing.x, badgeMin.y + badgeHeight);

		EBadgeStyle badgeStyle = !aIsShown
			? EBadgeStyle::Neutral
			: (aCategory.HasColor ? EBadgeStyle::Custom : EBadgeStyle::Important);

		DrawBadge(badgeMin, badgeMax, nullptr, aCategory.Name.c_str(), badgeStyle, aCategory.Color);

		return isClicked;
	}

	bool CAddonsPage::RenderLibraryCategories()
	{
		bool isChanged = false;

		/* Categories */
		ImGui::AlignTextToFramePadding();
		ImGui::TextDisabled("%s", Lang::Library::Categories.Text());

		ImGui::SameLine();
		float toggleWidth = ImGui::CalcTextSize(Lang::Library::ToggleAll.Text()).x + ImGui::GetStyle().FramePadding.x * 2.f;
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - toggleWidth);
		if (ImGui::SmallButton(Lang::Library::ToggleAll.Text()))
		{
			if (this->CategoryExcluded.empty())
			{
				for (const GW2::LibraryCategory_t& category : this->Categories)
				{
					this->CategoryExcluded.insert(category.Name);
				}
			}
			else
			{
				this->CategoryExcluded.clear();
			}

			isChanged = true;
		}

		const GW2::LibraryCategory_t* onlyShown = nullptr;
		int                           amtShown  = 0;

		for (const GW2::LibraryCategory_t& category : this->Categories)
		{
			auto it    = this->CategoryCounts.find(category.Name);
			int  count = it != this->CategoryCounts.end() ? it->second : 0;
			bool isShown = !this->CategoryExcluded.contains(category.Name);

			if (isShown)
			{
				onlyShown = &category;
				amtShown++;
			}

			if (CategoryRow(category, count, isShown))
			{
				if (!this->CategoryExcluded.erase(category.Name))
				{
					this->CategoryExcluded.insert(category.Name);
				}

				isChanged = true;
			}
		}

		/* The description only for a single category, several would just blend into a wall of text. */
		if (amtShown == 1 && onlyShown && !onlyShown->Description.empty())
		{
			ImGui::Spacing();
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
			ImGui::TextWrapped("%s", onlyShown->Description.c_str());
			ImGui::PopStyleColor();
		}

		return isChanged;
	}

	void CAddonsPage::RenderLibraryFilters()
	{
		const char* sources[] = { Lang::Nav::Addons.Text(), "ArcDPS" };

		int source = this->IsShowingExtensions ? 1 : 0;
		ImGui::SetNextItemWidth(-FLT_MIN);
		if (Segmented("Source", sources, IM_ARRAYSIZE(sources), &source))
		{
			this->IsShowingExtensions = source == 1;
			this->IsStale = true;
		}

		ImGui::Spacing();

		/* Extensions have no categories. */
		if (!this->IsShowingExtensions && this->RenderLibraryCategories())
		{
			this->IsStale = true;
		}

		/* Classifications, like the website: any, hide or only. */
		SectionHeader(Lang::Library::Classification.Text());

		const char* modes[] = { Lang::Library::FilterAny.Text(), Lang::Library::FilterHide.Text(), Lang::Library::FilterOnly.Text() };

		struct ClassificationFilter_t
		{
			const char*                                CtlId;
			const UI::CText*                           Label;
			Services::CSetting<EClassificationFilter>* Setting;
		};

		const ClassificationFilter_t filters[] =
		{
			{ "Macros",       &Lang::Library::BadgeMacros,       &this->FilterMacros       },
			{ "MemoryAccess", &Lang::Library::BadgeMemoryAccess, &this->FilterMemoryAccess },
			{ "GenAI",        &Lang::Library::BadgeGenAI,        &this->FilterGenAI        },
			{ "Modification", &Lang::Library::BadgeModification, &this->FilterModification }
		};

		for (const ClassificationFilter_t& filter : filters)
		{
			ImGui::TextUnformatted(filter.Label->Text());

			int mode = static_cast<int>(filter.Setting->Get());
			ImGui::SetNextItemWidth(-FLT_MIN);
			if (Segmented(filter.CtlId, modes, IM_ARRAYSIZE(modes), &mode))
			{
				filter.Setting->Set(static_cast<EClassificationFilter>(mode));
			}

			ImGui::Spacing();
		}
	}
}
