///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BindsCommon.h
/// Description  :  Layout helpers shared by the bind pages and the sections added to them.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <algorithm>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	inline void RenderBindsScrollPage(const std::function<void()>& aContent)
	{
		if (ImGui::BeginChild("Content", ImVec2(0.f, 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			aContent();
		}
		ImGui::EndChild();
	}

	inline float GetKeyWidth()
	{
		return ImGui::GetFontSize() * 10.f;
	}

	/* A key combination as a button of the key column, the full text as tooltip when it does not fit. */
	inline bool KeyButton(const std::string& aKeys)
	{
		bool isClicked = ImGui::Button(aKeys.c_str(), ImVec2(GetKeyWidth(), 0.f));

		if (ImGui::IsItemHovered() && ImGui::CalcTextSize(aKeys.c_str()).x > GetKeyWidth() - ImGui::GetStyle().FramePadding.x * 2.f)
		{
			ImGui::SetTooltip("%s", aKeys.c_str());
		}

		return isClicked;
	}

	template <typename TKey, typename TBind>
	std::vector<std::pair<std::string, std::pair<const TKey, TBind>*>> SortByName(std::unordered_map<TKey, TBind>& aBinds, const std::function<std::string(const TKey&)>& aName)
	{
		std::vector<std::pair<std::string, std::pair<const TKey, TBind>*>> sorted;
		sorted.reserve(aBinds.size());

		for (auto& entry : aBinds)
		{
			sorted.emplace_back(aName(entry.first), &entry);
		}

		std::sort(sorted.begin(), sorted.end(), [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });

		return sorted;
	}
}
