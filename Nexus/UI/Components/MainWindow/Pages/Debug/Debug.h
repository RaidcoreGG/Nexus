///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Debug.h
/// Description  :  Contains the debug page, which displays diagnostics for developers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <array>
#include <chrono>
#include <string>
#include <string_view>
#include <vector>

#include "Engine/Diagnostics/Profiler.h"
#include "UI/Controls/CtlPage.h"
#include "UI/Controls/CtlPagedView.h"

struct ImGuiTableColumnSortSpecs;

namespace Raidcore::Engine
{
	class CLoader;
}

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CDebugPage Class
	/// 	Developer tool. Its labels are raw identifiers and not translated.
	///----------------------------------------------------------------------------------------------------
	class CDebugPage : public UI::IPage
	{
		public:
		CDebugPage(Engine::Diagnostics::CProfiler* aProfiler, Engine::CLoader* aLoader);

		void Render() override;

		private:
		///----------------------------------------------------------------------------------------------------
		/// MarkerNode_t Struct
		/// 	A thread, or one level of a marker path on it. Stats is null for a level that is never called
		/// 	itself.
		///----------------------------------------------------------------------------------------------------
		struct MarkerNode_t
		{
			std::string                                 Name;
			std::string                                 Path;
			uint32_t                                    ThreadId    = 0;
			uint32_t                                    ThreadCount = 0;
			const Engine::Diagnostics::MarkerStats_t*   Stats = nullptr;
			std::vector<MarkerNode_t>                   Children;
		};

		///----------------------------------------------------------------------------------------------------
		/// MarkerShare_t Struct
		/// 	The self time of one marker on its thread: per frame on the render thread, otherwise per second.
		///----------------------------------------------------------------------------------------------------
		struct MarkerShare_t
		{
			const Engine::Diagnostics::MarkerStats_t*   Stats = nullptr;
			double                                      Value = 0;
		};

		///----------------------------------------------------------------------------------------------------
		/// OwnerShare_t Struct
		/// 	The self time of one owner's markers on a thread.
		///----------------------------------------------------------------------------------------------------
		struct OwnerShare_t
		{
			std::string                                 Owner;
			double                                      Value = 0;
			std::vector<MarkerShare_t>                  Markers;
		};

		///----------------------------------------------------------------------------------------------------
		/// ThreadCost_t Struct
		/// 	What a thread's time is made of. Total is the frame time on the render thread, otherwise the
		/// 	measured time per second.
		///----------------------------------------------------------------------------------------------------
		struct ThreadCost_t
		{
			std::string                                 Thread;
			uint32_t                                    ThreadId    = 0;
			uint32_t                                    ThreadCount = 0;
			bool                                        IsRender    = false;
			double                                      Total    = 0;
			std::vector<OwnerShare_t>                   Owners;
		};

		///----------------------------------------------------------------------------------------------------
		/// OwnerCost_t Struct
		/// 	One owner's time over every thread.
		///----------------------------------------------------------------------------------------------------
		struct OwnerCost_t
		{
			std::string                                         Owner;
			double                                              RenderMs    = 0; /* Per frame. */
			double                                              MsPerSecond = 0;
			double                                              CpuMsPerSecond = 0;
			double                                              MaxMs       = 0; /* Slowest call. */
			std::array<float, Engine::Diagnostics::PROFILER_BUCKETS> Series{};   /* Milliseconds per second. */
		};

		Engine::Diagnostics::CProfiler*                 Profiler = nullptr;
		Engine::CLoader*                                Loader   = nullptr;
		CPagedView                                      Pages{};

		std::vector<Engine::Diagnostics::MarkerStats_t> Stats{};
		const Engine::Diagnostics::MarkerStats_t*       Frame         = nullptr;
		double                                          WindowSeconds = 0;
		bool                                            HasCpuTime    = false;
		std::vector<MarkerNode_t>                       Tree{};
		std::vector<ThreadCost_t>                       Threads{};
		std::vector<OwnerCost_t>                        Owners{};
		std::chrono::steady_clock::time_point           StatsTime{};

		char                                            Filter[64]{};
		std::string                                     SelectedPath{};
		uint32_t                                        SelectedThread = 0;

		///----------------------------------------------------------------------------------------------------
		/// Refresh:
		/// 	Takes new statistics at a readable rate and derives the views from them.
		///----------------------------------------------------------------------------------------------------
		void Refresh();

		///----------------------------------------------------------------------------------------------------
		/// BuildCosts:
		/// 	Groups the self time of every marker by thread and owner. A marker belongs to the addon whose
		/// 	file name is one of its levels, otherwise to Nexus.
		///----------------------------------------------------------------------------------------------------
		void BuildCosts();

		///----------------------------------------------------------------------------------------------------
		/// GetOwnerIndex:
		/// 	Returns the position of aOwner among the owners, which picks its color.
		///----------------------------------------------------------------------------------------------------
		size_t GetOwnerIndex(std::string_view aOwner) const;

		///----------------------------------------------------------------------------------------------------
		/// RenderThreads:
		/// 	Renders the frame time and, per thread, a waterfall of what its time is made of.
		///----------------------------------------------------------------------------------------------------
		void RenderThreads();

		///----------------------------------------------------------------------------------------------------
		/// RenderAddons:
		/// 	Renders the time of every owner over all threads.
		///----------------------------------------------------------------------------------------------------
		void RenderAddons();

		///----------------------------------------------------------------------------------------------------
		/// RenderMarkers:
		/// 	Renders the time per call of every marker as a tree and the selected marker.
		///----------------------------------------------------------------------------------------------------
		void RenderMarkers();

		///----------------------------------------------------------------------------------------------------
		/// RenderIntervals:
		/// 	Renders the interval markers: the time between their calls and their rate.
		///----------------------------------------------------------------------------------------------------
		void RenderIntervals(float aValueWidth);

		///----------------------------------------------------------------------------------------------------
		/// RenderDetail:
		/// 	Renders the calls of aStats over the window and how their times are distributed.
		///----------------------------------------------------------------------------------------------------
		void RenderDetail(const Engine::Diagnostics::MarkerStats_t& aStats) const;

		///----------------------------------------------------------------------------------------------------
		/// FindStats:
		/// 	Returns the statistics of aPath on the thread aThreadId (0 for undeclared threads), or nullptr.
		///----------------------------------------------------------------------------------------------------
		const Engine::Diagnostics::MarkerStats_t* FindStats(std::string_view aPath, uint32_t aThreadId) const;

		///----------------------------------------------------------------------------------------------------
		/// BuildTree:
		/// 	Rebuilds the marker tree. A path called on several threads has a row per thread.
		///----------------------------------------------------------------------------------------------------
		void BuildTree();

		///----------------------------------------------------------------------------------------------------
		/// SortTree:
		/// 	Sorts every level of aNodes by the column of aSpec.
		///----------------------------------------------------------------------------------------------------
		static void SortTree(std::vector<MarkerNode_t>& aNodes, const ImGuiTableColumnSortSpecs& aSpec);

		///----------------------------------------------------------------------------------------------------
		/// IsVisible:
		/// 	Returns whether aNode or one of its children matches aFilter.
		///----------------------------------------------------------------------------------------------------
		static bool IsVisible(const MarkerNode_t& aNode, std::string_view aFilter);

		///----------------------------------------------------------------------------------------------------
		/// RenderNode:
		/// 	Renders aNode as a table row and, if open, its children. Clicking a row selects it.
		///----------------------------------------------------------------------------------------------------
		void RenderNode(const MarkerNode_t& aNode, std::string_view aFilter, int aDepth);
	};
}
