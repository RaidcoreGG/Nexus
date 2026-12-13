///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  DebugMarkers.cpp
/// Description  :  Contains the debug page's markers tab, the time per call of every marker.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Debug.h"

#include <algorithm>
#include <cfloat>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "DebugCommon.h"

namespace Raidcore::UI
{
	void CDebugPage::RenderMarkers()
	{
		const float lineHeight = ImGui::GetTextLineHeightWithSpacing();

		ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
		ImGui::InputTextWithHint("##Filter", ICON_FA_MAGNIFYING_GLASS " Filter", this->Filter, sizeof(this->Filter));

		TextHint(
			"Over the last %.0f s. Intervals are the time between calls; scopes the time per call, by thread, domain and owner, where CPU is the time it ran rather than waited. Click a marker for its details.",
			this->WindowSeconds
		);

		const Engine::Diagnostics::MarkerStats_t* selected = this->FindStats(this->SelectedPath, this->SelectedThread);

		/* Wide enough for the longest duration, so the values never clip. */
		const float valueWidth = ImGui::CalcTextSize("000.00 ms").x + ImGui::GetStyle().CellPadding.x * 2.0f;

		this->RenderIntervals(valueWidth);

		/* The details keep a fixed height below the table. */
		const float  detailHeight = selected ? lineHeight * 13.0f : 0.0f;
		const ImVec2 tableSize(0.0f, (std::max)(ImGui::GetContentRegionAvail().y - detailHeight, lineHeight * 4.0f));

		constexpr ImGuiTableFlags flags = ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg
			| ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;

		if (ImGui::BeginTable("##Markers", 5, flags, tableSize))
		{
			ImGui::TableSetupScrollFreeze(0, 1);
			ImGui::TableSetupColumn("Scope",   ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort);
			ImGui::TableSetupColumn("Avg",     ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, valueWidth);
			ImGui::TableSetupColumn("CPU",     ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, valueWidth);
			ImGui::TableSetupColumn("Max",     ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, valueWidth);
			ImGui::TableSetupColumn("History", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, lineHeight * 5.0f);
			ImGui::TableHeadersRow();

			if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs())
			{
				if (sortSpecs->SpecsCount > 0)
				{
					SortTree(this->Tree, sortSpecs->Specs[0]);
				}
			}

			const std::string_view filter = this->Filter;

			for (const MarkerNode_t& node : this->Tree)
			{
				this->RenderNode(node, filter, 0);
			}

			ImGui::EndTable();
		}

		if (selected)
		{
			this->RenderDetail(*selected);
		}
	}

	void CDebugPage::RenderIntervals(float aValueWidth)
	{
		using namespace Engine::Diagnostics;

		const float lineHeight = ImGui::GetTextLineHeightWithSpacing();

		constexpr ImGuiTableFlags flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit;

		if (!ImGui::BeginTable("##Intervals", 5, flags)) { return; }

		ImGui::TableSetupColumn("Interval",   ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableSetupColumn("Avg",        ImGuiTableColumnFlags_WidthFixed, aValueWidth);
		ImGui::TableSetupColumn("Per second", ImGuiTableColumnFlags_WidthFixed, aValueWidth);
		ImGui::TableSetupColumn("Max",        ImGuiTableColumnFlags_WidthFixed, aValueWidth);
		ImGui::TableSetupColumn("History",    ImGuiTableColumnFlags_WidthFixed, lineHeight * 5.0f);
		ImGui::TableHeadersRow();

		for (const MarkerStats_t& stats : this->Stats)
		{
			if (stats.Type != EMarkerType::Interval) { continue; }

			ImGui::PushID(static_cast<int>(stats.ThreadId));

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			const bool        isSelected = stats.Path == this->SelectedPath && stats.ThreadId == this->SelectedThread;
			const std::string label      = stats.Path + " on " + FormatThread(stats.Thread, stats.ThreadId, stats.ThreadCount);

			if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns))
			{
				this->SelectedPath   = isSelected ? std::string() : stats.Path;
				this->SelectedThread = isSelected ? 0 : stats.ThreadId;
			}

			ImGui::TableNextColumn();
			TextDuration(stats.AvgMs);

			ImGui::TableNextColumn();
			ImGui::Text("%.1f", stats.AvgMs > 0 ? 1000.0 / stats.AvgMs : 0.0);

			ImGui::TableNextColumn();
			TextDuration(stats.MaxMs);

			ImGui::TableNextColumn();
			RenderSparkline(stats.Path.c_str(), stats.MaxSeries);

			ImGui::PopID();
		}

		ImGui::EndTable();
	}

	void CDebugPage::RenderDetail(const Engine::Diagnostics::MarkerStats_t& aStats) const
	{
		using namespace Engine::Diagnostics;

		const float lineHeight = ImGui::GetTextLineHeightWithSpacing();

		ImGui::Separator();
		ImGui::TextUnformatted(aStats.Path.c_str());
		TextHint(
			"%llu calls in %.0f s (%.1f per second), on %s",
			static_cast<unsigned long long>(aStats.Calls),
			this->WindowSeconds,
			this->WindowSeconds > 0 ? aStats.Calls / this->WindowSeconds : 0.0,
			FormatThread(aStats.Thread, aStats.ThreadId, aStats.ThreadCount).c_str()
		);
		TextHint(
			"Average %s, 95 %% within %s, slowest %s, last %s.",
			FormatDuration(aStats.AvgMs).c_str(),
			FormatDuration(aStats.P95Ms).c_str(),
			FormatDuration(aStats.MaxMs).c_str(),
			FormatDuration(aStats.LastMs).c_str()
		);

		if (this->HasCpuTime && aStats.Type == EMarkerType::Scope && aStats.TotalMs > 0)
		{
			TextHint(
				"Running %s per call, %.0f %% of its time; the rest it waited.",
				FormatDuration(aStats.CpuAvgMs).c_str(),
				(std::min)(aStats.CpuTotalMs / aStats.TotalMs, 1.0) * 100.0
			);
		}

		RenderSeries("##Detail", aStats, lineHeight * 4.0f);

		/* Only the bins between the fastest and the slowest call. */
		size_t first = PROFILER_BINS;
		size_t last  = 0;

		for (size_t bin = 0; bin < PROFILER_BINS; bin++)
		{
			if (aStats.Histogram[bin] == 0) { continue; }

			first = (std::min)(first, bin);
			last  = bin;
		}

		if (first > last)
		{
			ImGui::TextDisabled("No calls in the window.");
			return;
		}

		std::vector<float> counts;

		for (size_t bin = first; bin <= last; bin++)
		{
			counts.push_back(static_cast<float>(aStats.Histogram[bin]));
		}

		const std::string overlay = "calls by time, " + FormatDuration(GetBinLowerMs(first)) + " - " + FormatDuration(GetBinUpperMs(last));

		ImGui::PlotHistogram(
			"##Histogram",
			counts.data(),
			static_cast<int>(counts.size()),
			0,
			overlay.c_str(),
			0.0f,
			FLT_MAX,
			ImVec2(ImGui::GetContentRegionAvail().x, lineHeight * 4.0f)
		);

		/* The plot's own tooltip only knows the bar's index. */
		if (ImGui::IsItemHovered())
		{
			const ImVec2 min   = ImGui::GetItemRectMin();
			const ImVec2 max   = ImGui::GetItemRectMax();
			const float  inner = max.x - min.x - ImGui::GetStyle().FramePadding.x * 2.0f;
			const float  x     = ImGui::GetIO().MousePos.x - min.x - ImGui::GetStyle().FramePadding.x;

			if (inner > 0 && x >= 0 && x < inner)
			{
				const size_t bin = first + (std::min)(static_cast<size_t>(x / inner * counts.size()), counts.size() - 1);

				ImGui::BeginTooltip();
				ImGui::Text(
					"%s - %s: %u calls",
					FormatDuration(GetBinLowerMs(bin)).c_str(),
					FormatDuration(GetBinUpperMs(bin)).c_str(),
					aStats.Histogram[bin]
				);
				ImGui::EndTooltip();
			}
		}
	}

	const Engine::Diagnostics::MarkerStats_t* CDebugPage::FindStats(std::string_view aPath, uint32_t aThreadId) const
	{
		if (aPath.empty()) { return nullptr; }

		auto it = std::find_if(this->Stats.begin(), this->Stats.end(), [aPath, aThreadId](const Engine::Diagnostics::MarkerStats_t& aStats)
		{
			return aStats.Path == aPath && aStats.ThreadId == aThreadId;
		});

		return it != this->Stats.end() ? &*it : nullptr;
	}

	void CDebugPage::BuildTree()
	{
		this->Tree.clear();

		for (const Engine::Diagnostics::MarkerStats_t& stats : this->Stats)
		{
			if (stats.Type == Engine::Diagnostics::EMarkerType::Interval) { continue; }

			auto threadIt = std::find_if(this->Tree.begin(), this->Tree.end(), [&stats](const MarkerNode_t& aNode)
			{
				return aNode.ThreadId == stats.ThreadId;
			});

			if (threadIt == this->Tree.end())
			{
				MarkerNode_t& added = this->Tree.emplace_back();
				added.ThreadId = stats.ThreadId;
				threadIt = this->Tree.end() - 1;
			}

			/* Undeclared threads are counted per marker, so the most of them stands for all. */
			if (threadIt->Name.empty() || stats.ThreadCount > threadIt->ThreadCount)
			{
				threadIt->Name        = FormatThread(stats.Thread, stats.ThreadId, stats.ThreadCount);
				threadIt->ThreadCount = stats.ThreadCount;
			}

			std::vector<MarkerNode_t>* level = &threadIt->Children;
			MarkerNode_t*              node  = nullptr;
			size_t                     begin = 0;

			while (begin <= stats.Path.size())
			{
				size_t end = stats.Path.find(Engine::Diagnostics::PROFILER_SEPARATOR, begin);

				if (end == std::string::npos) { end = stats.Path.size(); }

				const std::string_view name   = std::string_view(stats.Path).substr(begin, end - begin);
				const bool             isLast = end == stats.Path.size();

				auto it = std::find_if(level->begin(), level->end(), [name](const MarkerNode_t& aNode)
				{
					return aNode.Name == name;
				});

				if (it == level->end())
				{
					MarkerNode_t& added = level->emplace_back();
					added.Name     = name;
					added.Path     = stats.Path.substr(0, end);
					added.ThreadId = stats.ThreadId;
					it = level->end() - 1;
				}

				node  = &*it;
				level = &node->Children;
				begin = end + 1;
			}

			if (node)
			{
				node->Stats = &stats;
			}
		}
	}

	void CDebugPage::SortTree(std::vector<MarkerNode_t>& aNodes, const ImGuiTableColumnSortSpecs& aSpec)
	{
		const bool isAscending = aSpec.SortDirection == ImGuiSortDirection_Ascending;
		const int  column      = aSpec.ColumnIndex;

		/* Levels that were never measured sort as below every measured one. */
		auto value = [column](const MarkerNode_t& aNode) -> double
		{
			if (!aNode.Stats) { return -1.0; }

			switch (column)
			{
				case 2:  return aNode.Stats->CpuAvgMs;
				case 3:  return aNode.Stats->MaxMs;
				default: return aNode.Stats->AvgMs;
			}
		};

		std::stable_sort(aNodes.begin(), aNodes.end(), [isAscending, column, &value](const MarkerNode_t& aLeft, const MarkerNode_t& aRight)
		{
			if (column == 0)
			{
				return isAscending ? aLeft.Name < aRight.Name : aRight.Name < aLeft.Name;
			}

			return isAscending ? value(aLeft) < value(aRight) : value(aRight) < value(aLeft);
		});

		for (MarkerNode_t& node : aNodes)
		{
			SortTree(node.Children, aSpec);
		}
	}

	bool CDebugPage::IsVisible(const MarkerNode_t& aNode, std::string_view aFilter)
	{
		if (aFilter.empty() || aNode.Path.find(aFilter) != std::string::npos) { return true; }

		return std::any_of(aNode.Children.begin(), aNode.Children.end(), [aFilter](const MarkerNode_t& aChild)
		{
			return IsVisible(aChild, aFilter);
		});
	}

	void CDebugPage::RenderNode(const MarkerNode_t& aNode, std::string_view aFilter, int aDepth)
	{
		if (!IsVisible(aNode, aFilter)) { return; }

		const Engine::Diagnostics::MarkerStats_t* stats = aNode.Stats;

		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		ImGui::PushID(static_cast<int>(aNode.ThreadId));

		const bool isLeaf     = aNode.Children.empty();
		const bool isSelected = stats && aNode.Path == this->SelectedPath && stats->ThreadId == this->SelectedThread;

		ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanFullWidth;

		if (isLeaf)      { flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen; }
		if (aDepth <= 2) { flags |= ImGuiTreeNodeFlags_DefaultOpen; }
		if (isSelected)  { flags |= ImGuiTreeNodeFlags_Selected; }

		/* A match deep in a closed branch stays visible while filtering. */
		if (!aFilter.empty() && !isLeaf) { ImGui::SetNextItemOpen(true); }

		const bool isOpen = ImGui::TreeNodeEx(aNode.Name.c_str(), flags);

		if (stats && ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
		{
			this->SelectedPath   = isSelected ? std::string() : aNode.Path;
			this->SelectedThread = isSelected ? 0 : stats->ThreadId;
		}

		if (stats)
		{
			ImGui::TableNextColumn();
			TextDuration(stats->AvgMs);

			ImGui::TableNextColumn();
			TextCpuDuration(this->HasCpuTime, stats->CpuAvgMs);

			ImGui::TableNextColumn();
			TextDuration(stats->MaxMs);

			ImGui::TableNextColumn();
			RenderSparkline(aNode.Path.c_str(), stats->MaxSeries);
		}

		ImGui::PopID();

		if (isOpen && !isLeaf)
		{
			for (const MarkerNode_t& child : aNode.Children)
			{
				this->RenderNode(child, aFilter, aDepth + 1);
			}

			ImGui::TreePop();
		}
	}
}
