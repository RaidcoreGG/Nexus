///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  DebugAddons.cpp
/// Description  :  Contains the debug page's addons tab, the time of every owner over all threads.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Debug.h"

#include <algorithm>
#include <numeric>

#include "imgui/imgui.h"

#include "DebugCommon.h"

namespace Raidcore::UI
{
	void CDebugPage::RenderAddons()
	{
		const float  lineHeight = ImGui::GetTextLineHeightWithSpacing();
		const double frameMs    = this->Frame ? this->Frame->AvgMs : 0.0;

		TextHint(
			"Time of each addon and of Nexus over the last %.0f s. Per frame is the time on the render thread; per second adds every thread. CPU is the time spent running rather than waiting. History is the time per second.",
			this->WindowSeconds
		);

		constexpr ImGuiTableFlags flags = ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg
			| ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;

		if (!ImGui::BeginTable("##Owners", 7, flags)) { return; }

		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Owner",        ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort);
		ImGui::TableSetupColumn("Per frame",    ImGuiTableColumnFlags_PreferSortDescending);
		ImGui::TableSetupColumn("Of frame",     ImGuiTableColumnFlags_PreferSortDescending);
		ImGui::TableSetupColumn("Per second",   ImGuiTableColumnFlags_PreferSortDescending);
		ImGui::TableSetupColumn("CPU",          ImGuiTableColumnFlags_PreferSortDescending);
		ImGui::TableSetupColumn("Slowest call", ImGuiTableColumnFlags_PreferSortDescending);
		ImGui::TableSetupColumn("History",      ImGuiTableColumnFlags_NoSort | ImGuiTableColumnFlags_WidthFixed, lineHeight * 6.0f);
		ImGui::TableHeadersRow();

		std::vector<size_t> order(this->Owners.size());
		std::iota(order.begin(), order.end(), size_t{ 0 });

		if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs(); sortSpecs && sortSpecs->SpecsCount > 0)
		{
			const ImGuiTableColumnSortSpecs& spec = sortSpecs->Specs[0];
			const bool isAscending = spec.SortDirection == ImGuiSortDirection_Ascending;

			auto value = [&spec](const OwnerCost_t& aCost) -> double
			{
				switch (spec.ColumnIndex)
				{
					case 3:  return aCost.MsPerSecond;
					case 4:  return aCost.CpuMsPerSecond;
					case 5:  return aCost.MaxMs;
					default: return aCost.RenderMs; /* Per frame and its share sort alike. */
				}
			};

			std::stable_sort(order.begin(), order.end(), [this, &spec, &value, isAscending](size_t aLeft, size_t aRight)
			{
				const OwnerCost_t& left  = this->Owners[aLeft];
				const OwnerCost_t& right = this->Owners[aRight];

				if (spec.ColumnIndex == 0)
				{
					return isAscending ? left.Owner < right.Owner : right.Owner < left.Owner;
				}

				return isAscending ? value(left) < value(right) : value(right) < value(left);
			});
		}

		for (size_t index : order)
		{
			const OwnerCost_t& cost = this->Owners[index];

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			/* The same color as in the waterfall. */
			const ImVec2 pos  = ImGui::GetCursorScreenPos();
			const float  size = ImGui::GetTextLineHeight();
			ImGui::GetWindowDrawList()->AddRectFilled(pos, ImVec2(pos.x + size, pos.y + size), GetOwnerColor(index), ImGui::GetStyle().FrameRounding);
			ImGui::Dummy(ImVec2(size, size));
			ImGui::SameLine();
			ImGui::TextUnformatted(cost.Owner.c_str());

			ImGui::TableNextColumn();
			TextDuration(cost.RenderMs);

			ImGui::TableNextColumn();
			ImGui::Text("%.1f %%", frameMs > 0 ? cost.RenderMs / frameMs * 100.0 : 0.0);

			ImGui::TableNextColumn();
			TextDuration(cost.MsPerSecond, "/s");

			ImGui::TableNextColumn();
			TextCpuDuration(this->HasCpuTime, cost.CpuMsPerSecond, "/s");

			ImGui::TableNextColumn();
			TextDuration(cost.MaxMs);

			ImGui::TableNextColumn();
			RenderSparkline(cost.Owner.c_str(), cost.Series);
		}

		ImGui::EndTable();
	}
}
