///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  DebugCommon.h
/// Description  :  Contains the formatting and graphs shared by the debug page's tabs.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <array>
#include <chrono>
#include <span>
#include <string>

#include "imgui/imgui.h"

#include "Engine/Diagnostics/Profiler.h"

namespace Raidcore::UI
{
	/* The game frame. Its thread is the render thread. */
	constexpr const char* DEBUG_FRAME_MARKER = "Frame/Game";

	/* Owner of every marker that names no loaded addon. */
	constexpr const char* DEBUG_NEXUS_OWNER = "Nexus";

	/* Owner of the render thread's time outside every marker. */
	constexpr const char* DEBUG_GAME_OWNER = "Game";

	/* Stats change every frame; refreshed at this rate, so the values stay readable. */
	constexpr std::chrono::milliseconds DEBUG_STATS_INTERVAL{ 250 };

	///----------------------------------------------------------------------------------------------------
	/// OwnerCost_t Struct
	/// 	One owner's time over every thread.
	///----------------------------------------------------------------------------------------------------
	struct OwnerCost_t
	{
		std::string                                              Owner;
		double                                                   RenderMs       = 0; /* Per frame. */
		double                                                   MsPerSecond    = 0;
		double                                                   CpuMsPerSecond = 0;
		double                                                   MaxMs          = 0; /* Slowest call. */
		std::array<float, Engine::Diagnostics::PROFILER_BUCKETS> Series{};           /* Milliseconds per second. */
	};

	///----------------------------------------------------------------------------------------------------
	/// FormatDuration:
	/// 	Returns a duration in microseconds below one millisecond, otherwise in milliseconds.
	///----------------------------------------------------------------------------------------------------
	std::string FormatDuration(double aMilliseconds);

	///----------------------------------------------------------------------------------------------------
	/// FormatThread:
	/// 	Returns "<name> (<identifier>)" for a declared thread, otherwise "Any thread (<count> threads)".
	///----------------------------------------------------------------------------------------------------
	std::string FormatThread(const std::string& aName, uint32_t aThreadId, uint32_t aThreadCount);

	///----------------------------------------------------------------------------------------------------
	/// TextDuration:
	/// 	Renders FormatDuration followed by aSuffix.
	///----------------------------------------------------------------------------------------------------
	void TextDuration(double aMilliseconds, const char* aSuffix = "");

	///----------------------------------------------------------------------------------------------------
	/// TextHint:
	/// 	Renders formatted text in the disabled color, wrapped at the edge of the window.
	///----------------------------------------------------------------------------------------------------
	void TextHint(const char* aFormat, ...);

	///----------------------------------------------------------------------------------------------------
	/// TextCpuDuration:
	/// 	Renders TextDuration, or a dash if the system reports no CPU time.
	///----------------------------------------------------------------------------------------------------
	void TextCpuDuration(bool aHasCpuTime, double aMilliseconds, const char* aSuffix = "");

	///----------------------------------------------------------------------------------------------------
	/// RenderSeries:
	/// 	Renders the slowest call per bucket and, over it, the average per bucket. Optional reference times
	/// 	are drawn as lines.
	///----------------------------------------------------------------------------------------------------
	void RenderSeries(const char* aId, const Engine::Diagnostics::MarkerStats_t& aStats, float aHeight, std::span<const float> aReferences = {});

	///----------------------------------------------------------------------------------------------------
	/// RenderSparkline:
	/// 	Renders aValues as a line the height of the text, filling the available width.
	///----------------------------------------------------------------------------------------------------
	void RenderSparkline(const char* aId, std::span<const float> aValues);

	///----------------------------------------------------------------------------------------------------
	/// GetOwnerColor:
	/// 	Returns a color per owner index, derived from the style's histogram color.
	///----------------------------------------------------------------------------------------------------
	ImU32 GetOwnerColor(size_t aIndex, float aAlpha = 1.0f);

	///----------------------------------------------------------------------------------------------------
	/// RenderBar:
	/// 	Renders a bar of aValue starting at aOffset, scaled so aTotal fills the available width.
	///----------------------------------------------------------------------------------------------------
	void RenderBar(double aOffset, double aValue, double aTotal, ImU32 aColor);

	///----------------------------------------------------------------------------------------------------
	/// AddCost:
	/// 	Adds the self time of aStats to aCost. aFrame is the frame marker, nullptr without one.
	///----------------------------------------------------------------------------------------------------
	void AddCost(OwnerCost_t& aCost, const Engine::Diagnostics::MarkerStats_t& aStats, const Engine::Diagnostics::MarkerStats_t* aFrame, double aWindowSeconds);

	///----------------------------------------------------------------------------------------------------
	/// RenderMarkerDetail:
	/// 	Renders the calls of aStats over the window and how their times are distributed.
	///----------------------------------------------------------------------------------------------------
	void RenderMarkerDetail(const Engine::Diagnostics::MarkerStats_t& aStats, double aWindowSeconds, bool aHasCpuTime);
}
