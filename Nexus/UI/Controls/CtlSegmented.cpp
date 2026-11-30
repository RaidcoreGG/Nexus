///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlSegmented.cpp
/// Description  :  Row of mutually exclusive options.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlSegmented.h"

#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

namespace Raidcore::UI
{
	bool Segmented(const char* aId, const char* const* aLabels, int aCount, int* aValue)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float  width   = ImGui::CalcItemWidth();
		float  height  = ImGui::GetFrameHeight();
		float  segment = width / aCount;
		ImVec2 pos     = ImGui::GetCursorScreenPos();

		ImGui::PushID(aId);

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);

		bool isChanged = false;

		for (int i = 0; i < aCount; i++)
		{
			ImVec2 min = ImVec2(pos.x + segment * i, pos.y);
			ImVec2 max = ImVec2(min.x + segment, pos.y + height);

			ImGui::SetCursorScreenPos(min);
			ImGui::PushID(i);
			if (ImGui::InvisibleButton("##Segment", ImVec2(segment, height)) && *aValue != i)
			{
				*aValue   = i;
				isChanged = true;
			}
			bool isHovered = ImGui::IsItemHovered();
			ImGui::PopID();

			bool isActive = *aValue == i;

			if (isActive || isHovered)
			{
				ImDrawCornerFlags corners = (i == 0 ? ImDrawCornerFlags_Left : 0) | (i == aCount - 1 ? ImDrawCornerFlags_Right : 0);
				drawList->AddRectFilled(min, max, ImGui::GetColorU32(isActive ? ImGuiCol_ButtonActive : ImGuiCol_FrameBgHovered), style.FrameRounding, corners);
			}

			ImVec2 textSize = ImGui::CalcTextSize(aLabels[i]);
			drawList->PushClipRect(min, max, true);
			drawList->AddText(
				ImVec2(min.x + (segment - textSize.x) / 2.f, min.y + (height - textSize.y) / 2.f),
				ImGui::GetColorU32(isActive ? ImGuiCol_Text : ImGuiCol_TextDisabled),
				aLabels[i]
			);
			drawList->PopClipRect();
		}

		ImGui::PopID();

		ImGui::SetCursorScreenPos(pos);
		ImGui::Dummy(ImVec2(width, height));

		return isChanged;
	}
}
