///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlToggle.cpp
/// Description  :  On/off switch.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlToggle.h"

#include <algorithm>

#include "imgui/imgui.h"

#include "CtlPalette.h"

namespace Raidcore::UI
{
	float CalcToggleWidth()
	{
		return ImGui::GetFrameHeight() * 1.8f;
	}

	bool Toggle(const char* aId, bool* aValue)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float  height = ImGui::GetFrameHeight();
		float  width  = CalcToggleWidth();
		ImVec2 pos    = ImGui::GetCursorScreenPos();

		bool isChanged = ImGui::InvisibleButton(aId, ImVec2(width, height));
		if (isChanged)
		{
			*aValue = !*aValue;
		}

		bool isHovered = ImGui::IsItemHovered();

		ImU32 trackCol = ImGui::GetColorU32(GetNexusColor(*aValue ? ENexusColor::ToggleOn : ENexusColor::ToggleOff));

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), trackCol, style.FrameRounding);

		if (isHovered)
		{
			drawList->AddRect(pos, ImVec2(pos.x + width, pos.y + height), ImGui::GetColorU32(ImGuiCol_FrameBgHovered), style.FrameRounding);
		}

		float inset = height * 0.15f;
		float knob  = height - inset * 2.f;
		float knobX = *aValue ? pos.x + width - inset - knob : pos.x + inset;

		drawList->AddRectFilled(
			ImVec2(knobX, pos.y + inset),
			ImVec2(knobX + knob, pos.y + inset + knob),
			ImGui::GetColorU32(GetNexusColor(ENexusColor::ToggleKnob)),
			(std::max)(style.GrabRounding, style.FrameRounding - inset)
		);

		return isChanged;
	}
}
