///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  DebugCommon.cpp
/// Description  :  Contains the formatting and graphs shared by the debug page's tabs.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "DebugCommon.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <vector>

namespace Raidcore::UI
{
	std::string FormatThread(const std::string& aName, uint32_t aThreadId, uint32_t aThreadCount)
	{
		char buffer[160];

		if (aThreadId == 0)
		{
			snprintf(buffer, sizeof(buffer), "Any thread (%u %s)", aThreadCount, aThreadCount == 1 ? "thread" : "threads");
		}
		else
		{
			snprintf(buffer, sizeof(buffer), "%s (%u)", aName.c_str(), aThreadId);
		}

		return buffer;
	}

	std::string FormatDuration(double aMilliseconds)
	{
		char buffer[32];

		if (aMilliseconds < 1.0)
		{
			snprintf(buffer, sizeof(buffer), "%.1f \xC2\xB5s", aMilliseconds * 1000.0);
		}
		else
		{
			snprintf(buffer, sizeof(buffer), "%.2f ms", aMilliseconds);
		}

		return buffer;
	}

	void TextHint(const char* aFormat, ...)
	{
		va_list args;
		va_start(args, aFormat);
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyle().Colors[ImGuiCol_TextDisabled]);
		ImGui::TextWrappedV(aFormat, args);
		ImGui::PopStyleColor();
		va_end(args);
	}

	void TextCpuDuration(bool aHasCpuTime, double aMilliseconds, const char* aSuffix)
	{
		if (!aHasCpuTime)
		{
			ImGui::TextDisabled("-");
			return;
		}

		TextDuration(aMilliseconds, aSuffix);
	}

	void TextDuration(double aMilliseconds, const char* aSuffix)
	{
		ImGui::Text("%s%s", FormatDuration(aMilliseconds).c_str(), aSuffix);
	}

	void RenderSeries(const char* aId, const Engine::Diagnostics::MarkerStats_t& aStats, float aHeight, std::span<const float> aReferences)
	{
		float scale = *std::max_element(aStats.MaxSeries.begin(), aStats.MaxSeries.end());

		for (float reference : aReferences)
		{
			scale = (std::max)(scale, reference);
		}

		scale = scale > 0 ? scale * 1.1f : 1.0f;

		const ImVec2 size(ImGui::GetContentRegionAvail().x, aHeight);
		const ImVec2 pos = ImGui::GetCursorScreenPos();

		const std::string overlay = "avg " + FormatDuration(aStats.AvgMs) + ", max " + FormatDuration(aStats.MaxMs)
			+ " over " + std::to_string(Engine::Diagnostics::PROFILER_WINDOW.count()) + " s";

		ImGui::PushID(aId);
		ImGui::PlotLines("##Max", aStats.MaxSeries.data(), static_cast<int>(aStats.MaxSeries.size()), 0, overlay.c_str(), 0.0f, scale, size);

		const ImVec2 frameMin = ImGui::GetItemRectMin();
		const ImVec2 frameMax = ImGui::GetItemRectMax();

		/* The average over the maximum, in the second plot color of the style. */
		ImGui::SetCursorScreenPos(pos);
		ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
		ImGui::PushStyleColor(ImGuiCol_PlotLines, ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram));
		ImGui::PlotLines("##Avg", aStats.AvgSeries.data(), static_cast<int>(aStats.AvgSeries.size()), 0, nullptr, 0.0f, scale, size);
		ImGui::PopStyleColor(2);
		ImGui::PopID();

		const ImGuiStyle& style  = ImGui::GetStyle();
		ImDrawList*       draw   = ImGui::GetWindowDrawList();
		const float       top    = frameMin.y + style.FramePadding.y;
		const float       bottom = frameMax.y - style.FramePadding.y;

		for (float reference : aReferences)
		{
			const float y = bottom - (bottom - top) * (reference / scale);
			draw->AddLine(ImVec2(frameMin.x, y), ImVec2(frameMax.x, y), ImGui::GetColorU32(ImGuiCol_TextDisabled));
			draw->AddText(ImVec2(frameMin.x + style.FramePadding.x, y - ImGui::GetTextLineHeight()), ImGui::GetColorU32(ImGuiCol_TextDisabled), FormatDuration(reference).c_str());
		}
	}

	void RenderSparkline(const char* aId, std::span<const float> aValues)
	{
		ImGui::PushID(aId);
		ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
		ImGui::PlotLines("##Sparkline", aValues.data(), static_cast<int>(aValues.size()), 0, nullptr, 0.0f, FLT_MAX, ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetTextLineHeight()));
		ImGui::PopStyleVar();
		ImGui::PopStyleColor();
		ImGui::PopID();
	}

	ImU32 GetOwnerColor(size_t aIndex, float aAlpha)
	{
		const ImVec4 base = ImGui::GetStyleColorVec4(ImGuiCol_PlotHistogram);

		float hue, saturation, value;
		ImGui::ColorConvertRGBtoHSV(base.x, base.y, base.z, hue, saturation, value);

		/* Steps of the golden ratio keep neighboring owners apart in hue. */
		hue        = std::fmod(hue + static_cast<float>(aIndex) * 0.618034f, 1.0f);
		saturation = (std::max)(saturation, 0.5f);
		value      = (std::max)(value, 0.6f);

		ImVec4 color(0, 0, 0, base.w * aAlpha);
		ImGui::ColorConvertHSVtoRGB(hue, saturation, value, color.x, color.y, color.z);

		return ImGui::GetColorU32(color);
	}

	void RenderBar(double aOffset, double aValue, double aTotal, ImU32 aColor)
	{
		const ImVec2 pos    = ImGui::GetCursorScreenPos();
		const float  width  = ImGui::GetContentRegionAvail().x;
		const float  height = ImGui::GetTextLineHeight();

		if (aTotal > 0 && width > 0)
		{
			const float start = pos.x + width * static_cast<float>((std::min)(aOffset / aTotal, 1.0));
			const float end   = (std::min)(start + (std::max)(width * static_cast<float>(aValue / aTotal), 1.0f), pos.x + width);

			ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(start, pos.y), ImVec2(end, pos.y + height), aColor, ImGui::GetStyle().FrameRounding);
		}

		ImGui::Dummy(ImVec2(width, height));
	}

	void AddCost(OwnerCost_t& aCost, const Engine::Diagnostics::MarkerStats_t& aStats, const Engine::Diagnostics::MarkerStats_t* aFrame, double aWindowSeconds)
	{
		using namespace Engine::Diagnostics;

		const double seconds       = (std::max)(aWindowSeconds, 1e-3);
		const double bucketSeconds = std::chrono::duration<double>(PROFILER_BUCKET).count();

		if (aFrame && aFrame->Calls > 0 && aStats.ThreadId == aFrame->ThreadId)
		{
			aCost.RenderMs += aStats.SelfTotalMs / static_cast<double>(aFrame->Calls);
		}

		aCost.MsPerSecond    += aStats.SelfTotalMs / seconds;
		aCost.CpuMsPerSecond += aStats.SelfCpuTotalMs / seconds;
		aCost.MaxMs           = (std::max)(aCost.MaxMs, aStats.MaxMs);

		for (size_t i = 0; i < PROFILER_BUCKETS; i++)
		{
			aCost.Series[i] += static_cast<float>(aStats.SelfTotalSeries[i] / bucketSeconds);
		}
	}

	void RenderMarkerDetail(const Engine::Diagnostics::MarkerStats_t& aStats, double aWindowSeconds, bool aHasCpuTime)
	{
		using namespace Engine::Diagnostics;

		const float lineHeight = ImGui::GetTextLineHeightWithSpacing();

		ImGui::Separator();
		ImGui::TextUnformatted(aStats.Path.c_str());
		TextHint(
			"%llu calls in %.0f s (%.1f per second), on %s",
			static_cast<unsigned long long>(aStats.Calls),
			aWindowSeconds,
			aWindowSeconds > 0 ? aStats.Calls / aWindowSeconds : 0.0,
			FormatThread(aStats.Thread, aStats.ThreadId, aStats.ThreadCount).c_str()
		);
		TextHint(
			"Average %s, 95 %% within %s, slowest %s, last %s.",
			FormatDuration(aStats.AvgMs).c_str(),
			FormatDuration(aStats.P95Ms).c_str(),
			FormatDuration(aStats.MaxMs).c_str(),
			FormatDuration(aStats.LastMs).c_str()
		);

		if (aHasCpuTime && aStats.Type == EMarkerType::Scope && aStats.TotalMs > 0)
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
}
