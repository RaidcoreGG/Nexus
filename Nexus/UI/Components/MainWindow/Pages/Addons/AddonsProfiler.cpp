///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsProfiler.cpp
/// Description  :  Profiler tab of the selected installed addon.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addons.h"

#include <algorithm>
#include <cfloat>
#include <cstring>
#include <numeric>

#include "imgui/imgui.h"

#include "Host/GW2/Addons/Addon.h"
#include "UI/Components/MainWindow/Pages/Debug/DebugCommon.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// FindLevel:
	/// 	Returns the position of the level of aPath that is aFile, or npos. Case-insensitive, like the
	/// 	file system.
	///----------------------------------------------------------------------------------------------------
	static size_t FindLevel(const std::string& aPath, const std::string& aFile)
	{
		for (size_t begin = 0; begin <= aPath.size();)
		{
			const size_t end = (std::min)(aPath.find(Engine::Diagnostics::PROFILER_SEPARATOR, begin), aPath.size());

			if (end - begin == aFile.size() && _strnicmp(aPath.c_str() + begin, aFile.c_str(), aFile.size()) == 0)
			{
				return begin;
			}

			begin = end + 1;
		}

		return std::string::npos;
	}

	void CAddonsPage::RefreshProfiler(const std::string& aFile)
	{
		using namespace Engine::Diagnostics;

		const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

		if (this->ProfilerFile == aFile && now - this->ProfilerTime < DEBUG_STATS_INTERVAL) { return; }

		this->ProfilerFile = aFile;
		this->ProfilerTime = now;
		this->ProfilerFrame.reset();
		this->ProfilerStats.clear();

		for (MarkerStats_t& stats : this->Profiler->GetStats())
		{
			if (stats.Type == EMarkerType::Interval)
			{
				if (stats.Path == DEBUG_FRAME_MARKER)
				{
					this->ProfilerFrame = std::make_unique<MarkerStats_t>(std::move(stats));
				}
			}
			else if (FindLevel(stats.Path, aFile) != std::string::npos)
			{
				this->ProfilerStats.push_back(std::move(stats));
			}
		}
	}

	void CAddonsPage::RenderProfilerTab(GW2::CAddon* aAddon)
	{
		using namespace Engine::Diagnostics;

		const std::string file = aAddon->GetLocation().filename().string();

		this->RefreshProfiler(file);

		if (this->ProfilerStats.empty())
		{
			ImGui::TextDisabled("Nothing of this addon was measured yet.");
			return;
		}

		const float  lineHeight    = ImGui::GetTextLineHeightWithSpacing();
		const double windowSeconds = this->Profiler->GetWindowSeconds();
		const bool   hasCpuTime    = this->Profiler->HasCpuTime();
		const double frameMs       = this->ProfilerFrame ? this->ProfilerFrame->AvgMs : 0.0;

		OwnerCost_t cost{};

		for (const MarkerStats_t& stats : this->ProfilerStats)
		{
			AddCost(cost, stats, this->ProfilerFrame.get(), windowSeconds);
		}

		TextHint(
			"Time of this addon's callbacks over the last %.0f s. Per frame is the time on the render thread; per second adds every thread. CPU is the time spent running rather than waiting. Threads the addon runs itself are not measured.",
			windowSeconds
		);

		if (ImGui::BeginTable("##Summary", 5, ImGuiTableFlags_SizingStretchSame))
		{
			ImGui::TableSetupColumn("Per frame");
			ImGui::TableSetupColumn("Of frame");
			ImGui::TableSetupColumn("Per second");
			ImGui::TableSetupColumn("CPU");
			ImGui::TableSetupColumn("Slowest call");
			ImGui::TableHeadersRow();

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			TextDuration(cost.RenderMs);

			ImGui::TableNextColumn();
			ImGui::Text("%.1f %%", frameMs > 0 ? cost.RenderMs / frameMs * 100.0 : 0.0);

			ImGui::TableNextColumn();
			TextDuration(cost.MsPerSecond, "/s");

			ImGui::TableNextColumn();
			TextCpuDuration(hasCpuTime, cost.CpuMsPerSecond, "/s");

			ImGui::TableNextColumn();
			TextDuration(cost.MaxMs);

			ImGui::EndTable();
		}

		ImGui::PlotLines(
			"##History",
			cost.Series.data(),
			static_cast<int>(cost.Series.size()),
			0,
			"time per second",
			0.0f,
			FLT_MAX,
			ImVec2(ImGui::GetContentRegionAvail().x, lineHeight * 4.0f)
		);

		constexpr ImGuiTableFlags flags = ImGuiTableFlags_Sortable | ImGuiTableFlags_RowBg
			| ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit;

		if (ImGui::BeginTable("##Markers", 7, flags))
		{
			ImGui::TableSetupColumn("Marker",     ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_DefaultSort);
			ImGui::TableSetupColumn("Thread");
			ImGui::TableSetupColumn("Calls/s",    ImGuiTableColumnFlags_PreferSortDescending);
			ImGui::TableSetupColumn("Per second", ImGuiTableColumnFlags_PreferSortDescending);
			ImGui::TableSetupColumn("Avg",        ImGuiTableColumnFlags_PreferSortDescending);
			ImGui::TableSetupColumn("Max",        ImGuiTableColumnFlags_PreferSortDescending);
			ImGui::TableSetupColumn("History",    ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort, lineHeight * 5.0f);
			ImGui::TableHeadersRow();

			std::vector<size_t> order(this->ProfilerStats.size());
			std::iota(order.begin(), order.end(), size_t{ 0 });

			if (ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs(); sortSpecs && sortSpecs->SpecsCount > 0)
			{
				const int  column      = sortSpecs->Specs[0].ColumnIndex;
				const bool isAscending = sortSpecs->Specs[0].SortDirection == ImGuiSortDirection_Ascending;

				auto isLess = [column](const MarkerStats_t& aLeft, const MarkerStats_t& aRight)
				{
					switch (column)
					{
						case 1:  return aLeft.Thread < aRight.Thread;
						case 2:  return aLeft.Calls < aRight.Calls;
						case 3:  return aLeft.SelfTotalMs < aRight.SelfTotalMs;
						case 4:  return aLeft.AvgMs < aRight.AvgMs;
						case 5:  return aLeft.MaxMs < aRight.MaxMs;
						default: return aLeft.Path < aRight.Path;
					}
				};

				std::stable_sort(order.begin(), order.end(), [&](size_t aLeft, size_t aRight)
				{
					const MarkerStats_t& left  = this->ProfilerStats[aLeft];
					const MarkerStats_t& right = this->ProfilerStats[aRight];

					return isAscending ? isLess(left, right) : isLess(right, left);
				});
			}

			const double seconds = (std::max)(windowSeconds, 1e-3);

			for (size_t index : order)
			{
				const MarkerStats_t& stats = this->ProfilerStats[index];

				/* Every row is this addon's, so its file name is left out. */
				std::string  label = stats.Path;
				const size_t level = FindLevel(label, file);
				label.erase(level > 0 ? level - 1 : 0, file.size() + 1);

				ImGui::PushID(static_cast<int>(stats.ThreadId));
				ImGui::PushID(stats.Path.c_str());

				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				const bool isSelected = stats.Path == this->ProfilerSelectedPath && stats.ThreadId == this->ProfilerSelectedThread;

				if (ImGui::Selectable(label.c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns))
				{
					this->ProfilerSelectedPath   = isSelected ? std::string() : stats.Path;
					this->ProfilerSelectedThread = isSelected ? 0 : stats.ThreadId;
				}

				ImGui::TableNextColumn();
				ImGui::TextUnformatted(FormatThread(stats.Thread, stats.ThreadId, stats.ThreadCount).c_str());

				ImGui::TableNextColumn();
				ImGui::Text("%.1f", stats.Calls / seconds);

				ImGui::TableNextColumn();
				TextDuration(stats.SelfTotalMs / seconds, "/s");

				ImGui::TableNextColumn();
				TextDuration(stats.AvgMs);

				ImGui::TableNextColumn();
				TextDuration(stats.MaxMs);

				ImGui::TableNextColumn();
				RenderSparkline("##Row", stats.MaxSeries);

				ImGui::PopID();
				ImGui::PopID();
			}

			ImGui::EndTable();
		}

		auto selected = std::find_if(this->ProfilerStats.begin(), this->ProfilerStats.end(), [this](const MarkerStats_t& aStats)
		{
			return aStats.Path == this->ProfilerSelectedPath && aStats.ThreadId == this->ProfilerSelectedThread;
		});

		if (selected != this->ProfilerStats.end())
		{
			RenderMarkerDetail(*selected, windowSeconds, hasCpuTime);
		}
	}
}
