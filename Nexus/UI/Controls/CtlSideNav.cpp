///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlSideNav.cpp
/// Description  :  Side navigation entries.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlSideNav.h"

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	void SelectionFrame(ImVec2 aMin, ImVec2 aMax, bool aIsActive, bool aIsHovered)
	{
		ImGuiStyle& style    = ImGui::GetStyle();
		ImDrawList* drawList = ImGui::GetWindowDrawList();

		if (aIsActive)
		{
			drawList->AddRectFilled(aMin, aMax, ImGui::GetColorU32(ImGuiCol_Header), style.FrameRounding);
			drawList->AddRect(aMin, aMax, ImGui::GetColorU32(ImGuiCol_HeaderActive), style.FrameRounding);
		}
		else if (aIsHovered)
		{
			drawList->AddRectFilled(aMin, aMax, ImGui::GetColorU32(ImGuiCol_HeaderHovered), style.FrameRounding);
		}
	}

	bool SideNavItem(const char* aGlyph, const char* aLabel, bool aIsActive)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float  width  = ImGui::GetContentRegionAvail().x;
		float  height = ImGui::GetFrameHeight() + style.FramePadding.y * 2.f;
		ImVec2 pos    = ImGui::GetCursorScreenPos();
		ImVec2 max    = ImVec2(pos.x + width, pos.y + height);

		bool isClicked = ImGui::InvisibleButton(aLabel, ImVec2(width, height));
		bool isHovered = ImGui::IsItemHovered();

		SelectionFrame(pos, max, aIsActive, isHovered);

		ImDrawList* drawList = ImGui::GetWindowDrawList();

		float textX = pos.x + style.FramePadding.x * 2.f;
		float textY = pos.y + (height - ImGui::GetTextLineHeight()) / 2.f;

		if (aGlyph)
		{
			drawList->AddText(ImVec2(textX, textY), ImGui::GetColorU32(aIsActive ? ImGuiCol_Text : ImGuiCol_TextDisabled), aGlyph);
			textX += ImGui::GetFontSize() + style.ItemInnerSpacing.x * 2.f;
		}

		drawList->PushClipRect(pos, max, true);
		drawList->AddText(ImVec2(textX, textY), ImGui::GetColorU32(ImGuiCol_Text), aLabel);
		drawList->PopClipRect();

		return isClicked;
	}

	bool SideNavIcon(const char* aId, const char* aGlyph, const char* aTooltip, bool aIsActive, float aSize)
	{
		ImVec2 pos = ImGui::GetCursorScreenPos();
		ImVec2 max = ImVec2(pos.x + aSize, pos.y + aSize);

		bool isClicked = ImGui::InvisibleButton(aId, ImVec2(aSize, aSize));
		bool isHovered = ImGui::IsItemHovered();

		SelectionFrame(pos, max, aIsActive, isHovered);

		ImVec2 glyphSize = ImGui::CalcTextSize(aGlyph);
		ImGui::GetWindowDrawList()->AddText(
			ImVec2(pos.x + (aSize - glyphSize.x) / 2.f, pos.y + (aSize - glyphSize.y) / 2.f),
			ImGui::GetColorU32(aIsActive || isHovered ? ImGuiCol_Text : ImGuiCol_TextDisabled),
			aGlyph
		);

		if (aTooltip && isHovered)
		{
			ImGui::SetTooltip("%s", aTooltip);
		}

		return isClicked;
	}

	void SideNavHeader(const char* aText)
	{
		ImGui::Spacing();
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetStyle().FramePadding.x * 2.f);
		ImGui::TextDisabled("%s", aText);
	}
}
