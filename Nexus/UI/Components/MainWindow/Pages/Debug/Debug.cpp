///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Debug.cpp
/// Description  :  Contains the debug page, which displays diagnostics for developers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Debug.h"

#include <algorithm>
#include <cctype>
#include <map>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "DebugCommon.h"
#include "Engine/Loader/LdrAddonBase.h"
#include "Engine/Loader/Loader.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	/* Stats change every frame; refreshed at this rate, so the values stay readable. */
	constexpr std::chrono::milliseconds DEBUG_STATS_INTERVAL{ 250 };

	CDebugPage::CDebugPage(Engine::Diagnostics::CProfiler* aProfiler, Engine::CLoader* aLoader)
	{
		this->Profiler = aProfiler;
		this->Loader   = aLoader;

		this->Title     = Lang::Nav::Debug;
		this->IconGlyph = ICON_FA_BUG;

		this->Pages.AddPage(ICON_FA_BARS_STAGGERED, std::string("Threads"), [this]()
		{
			this->Refresh();
			this->RenderThreads();
		});

		this->Pages.AddPage(ICON_FA_PUZZLE_PIECE, std::string("Addons"), [this]()
		{
			this->Refresh();
			this->RenderAddons();
		});

		this->Pages.AddPage(ICON_FA_GAUGE_HIGH, std::string("Markers"), [this]()
		{
			this->Refresh();
			this->RenderMarkers();
		});
	}

	void CDebugPage::Render()
	{
		this->Pages.Render();
	}

	void CDebugPage::Refresh()
	{
		if (!this->Profiler) { return; }

		const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

		if (now - this->StatsTime < DEBUG_STATS_INTERVAL) { return; }

		this->Stats         = this->Profiler->GetStats();
		this->WindowSeconds = this->Profiler->GetWindowSeconds();
		this->HasCpuTime    = this->Profiler->HasCpuTime();
		this->StatsTime     = now;
		auto frameIt = std::find_if(this->Stats.begin(), this->Stats.end(), [](const Engine::Diagnostics::MarkerStats_t& aStats)
		{
			return aStats.Type == Engine::Diagnostics::EMarkerType::Interval && aStats.Path == DEBUG_FRAME_MARKER;
		});

		this->Frame = frameIt != this->Stats.end() ? &*frameIt : nullptr;

		this->BuildCosts();
		this->BuildTree();
	}

	void CDebugPage::BuildCosts()
	{
		using namespace Engine::Diagnostics;

		this->Threads.clear();
		this->Owners.clear();

		/* Case-insensitive, like the file system. */
		auto toLower = [](std::string_view aText)
		{
			std::string result(aText);
			std::transform(result.begin(), result.end(), result.begin(), [](unsigned char aChar) { return static_cast<char>(std::tolower(aChar)); });
			return result;
		};

		std::map<std::string, std::string, std::less<>> addons;

		if (this->Loader)
		{
			for (Engine::IAddon* addon : this->Loader->GetAddons())
			{
				addons.emplace(toLower(addon->GetLocation().filename().string()), addon->GetName());
			}
		}

		const uint32_t         renderThread  = this->Frame ? this->Frame->ThreadId : 0;
		const double           frames        = this->Frame ? static_cast<double>(this->Frame->Calls) : 0.0;
		const double           seconds       = (std::max)(this->WindowSeconds, 1e-3);
		const double           bucketSeconds = std::chrono::duration<double>(PROFILER_BUCKET).count();

		for (const MarkerStats_t& stats : this->Stats)
		{
			/* An interval is time between calls, not time spent. */
			if (stats.Type == EMarkerType::Interval) { continue; }

			std::string owner = DEBUG_NEXUS_OWNER;

			for (size_t begin = 0; begin <= stats.Path.size();)
			{
				size_t end = stats.Path.find(PROFILER_SEPARATOR, begin);

				if (end == std::string::npos) { end = stats.Path.size(); }

				if (auto it = addons.find(toLower(std::string_view(stats.Path).substr(begin, end - begin))); it != addons.end())
				{
					owner = it->second;
					break;
				}

				begin = end + 1;
			}

			const bool   isRender = frames > 0 && stats.ThreadId == renderThread;
			const double value    = isRender ? stats.SelfTotalMs / frames : stats.SelfTotalMs / seconds;

			auto threadIt = std::find_if(this->Threads.begin(), this->Threads.end(), [&stats](const ThreadCost_t& aThread)
			{
				return aThread.ThreadId == stats.ThreadId;
			});

			if (threadIt == this->Threads.end())
			{
				ThreadCost_t& added = this->Threads.emplace_back();
				added.Thread   = stats.Thread;
				added.ThreadId = stats.ThreadId;
				added.IsRender = isRender;
				threadIt = this->Threads.end() - 1;
			}

			threadIt->ThreadCount = (std::max)(threadIt->ThreadCount, stats.ThreadCount);

			auto shareIt = std::find_if(threadIt->Owners.begin(), threadIt->Owners.end(), [&owner](const OwnerShare_t& aShare)
			{
				return aShare.Owner == owner;
			});

			if (shareIt == threadIt->Owners.end())
			{
				threadIt->Owners.push_back(OwnerShare_t{ owner });
				shareIt = threadIt->Owners.end() - 1;
			}

			shareIt->Value += value;
			shareIt->Markers.push_back(MarkerShare_t{ &stats, value });

			auto costIt = std::find_if(this->Owners.begin(), this->Owners.end(), [&owner](const OwnerCost_t& aCost)
			{
				return aCost.Owner == owner;
			});

			if (costIt == this->Owners.end())
			{
				this->Owners.push_back(OwnerCost_t{ owner });
				costIt = this->Owners.end() - 1;
			}

			if (isRender) { costIt->RenderMs += value; }

			costIt->MsPerSecond    += stats.SelfTotalMs / seconds;
			costIt->CpuMsPerSecond += stats.SelfCpuTotalMs / seconds;
			costIt->MaxMs        = (std::max)(costIt->MaxMs, stats.MaxMs);

			for (size_t i = 0; i < PROFILER_BUCKETS; i++)
			{
				costIt->Series[i] += static_cast<float>(stats.SelfTotalSeries[i] / bucketSeconds);
			}
		}

		for (ThreadCost_t& thread : this->Threads)
		{
			double measured = 0;

			for (OwnerShare_t& share : thread.Owners)
			{
				measured += share.Value;

				std::sort(share.Markers.begin(), share.Markers.end(), [](const MarkerShare_t& aLeft, const MarkerShare_t& aRight)
				{
					return aLeft.Stats->Path < aRight.Stats->Path;
				});
			}

			std::sort(thread.Owners.begin(), thread.Owners.end(), [](const OwnerShare_t& aLeft, const OwnerShare_t& aRight)
			{
				return aLeft.Owner < aRight.Owner;
			});

			thread.Total = measured;

			/* What the render thread spends outside every marker is the game's own frame. */
			if (thread.IsRender && this->Frame)
			{
				thread.Owners.push_back(OwnerShare_t{ DEBUG_GAME_OWNER, (std::max)(this->Frame->AvgMs - measured, 0.0) });
				thread.Total = (std::max)(this->Frame->AvgMs, measured);
			}
		}

		std::stable_sort(this->Threads.begin(), this->Threads.end(), [](const ThreadCost_t& aLeft, const ThreadCost_t& aRight)
		{
			if (aLeft.IsRender != aRight.IsRender) { return aLeft.IsRender; }
			if (aLeft.Thread != aRight.Thread) { return aLeft.Thread < aRight.Thread; }
			return aLeft.ThreadId < aRight.ThreadId;
		});

		std::sort(this->Owners.begin(), this->Owners.end(), [](const OwnerCost_t& aLeft, const OwnerCost_t& aRight)
		{
			return aLeft.Owner < aRight.Owner;
		});
	}

	size_t CDebugPage::GetOwnerIndex(std::string_view aOwner) const
	{
		auto it = std::find_if(this->Owners.begin(), this->Owners.end(), [aOwner](const OwnerCost_t& aCost)
		{
			return aCost.Owner == aOwner;
		});

		return static_cast<size_t>(it - this->Owners.begin());
	}
}
