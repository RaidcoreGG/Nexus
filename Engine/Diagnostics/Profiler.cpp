///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Profiler.cpp
/// Description  :  Contains the profiler, which measures the time of each call per marker.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Profiler.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <intrin.h>
#include <memory>
#include <windows.h>

namespace Raidcore::Engine::Diagnostics
{
	/* Read by the context-free macros, so set only while the profiler exists. */
	static std::atomic<CProfiler*> s_Profiler = nullptr;

	thread_local CProfileScope* s_CurrentScope = nullptr;

	/* Calls started by Begin on this thread, innermost last. */
	thread_local std::vector<std::unique_ptr<CProfileScope>> s_Begun;

	/* Tells the threads' data of one profiler from a profiler created later. */
	static std::atomic<uint64_t> s_Generation = 0;

	thread_local CProfiler::Thread_t* CProfiler::CurrentThread     = nullptr;
	thread_local uint64_t             CProfiler::CurrentGeneration = 0;

	/* Set by NameThread; markers of other threads are not kept apart by thread. */
	thread_local bool        s_IsThreadDeclared = false;
	thread_local std::string s_ThreadName;

	static uint64_t GetThreadCycles()
	{
		ULONG64 cycles = 0;
		QueryThreadCycleTime(GetCurrentThread(), &cycles);
		return cycles;
	}

	static int64_t ToNs(std::chrono::steady_clock::duration aDuration)
	{
		return std::chrono::duration_cast<std::chrono::nanoseconds>(aDuration).count();
	}

	static double ToMs(int64_t aNs)
	{
		return static_cast<double>(aNs) / 1e6;
	}

	/* The first bin ends here; every following bin is 2^(1/4) times longer than the one before. */
	constexpr double PROFILER_BIN_BASE_NS = 100.0;
	constexpr double PROFILER_BINS_PER_DOUBLING = 4.0;

	static size_t GetBin(int64_t aNs)
	{
		if (aNs < PROFILER_BIN_BASE_NS) { return 0; }

		const double bin = 1.0 + std::floor(std::log2(static_cast<double>(aNs) / PROFILER_BIN_BASE_NS) * PROFILER_BINS_PER_DOUBLING);
		return (std::min)(static_cast<size_t>(bin), PROFILER_BINS - 1);
	}

	static int64_t GetEpoch(std::chrono::steady_clock::time_point aTime)
	{
		return aTime.time_since_epoch() / PROFILER_BUCKET;
	}

	double GetBinLowerMs(size_t aBin)
	{
		if (aBin == 0) { return 0; }

		return PROFILER_BIN_BASE_NS * std::exp2(static_cast<double>(aBin - 1) / PROFILER_BINS_PER_DOUBLING) / 1e6;
	}

	double GetBinUpperMs(size_t aBin)
	{
		return PROFILER_BIN_BASE_NS * std::exp2(static_cast<double>(aBin) / PROFILER_BINS_PER_DOUBLING) / 1e6;
	}

	///----------------------------------------------------------------------------------------------------
	/// GetThreadDescription:
	/// 	Returns the description of the calling thread, or an empty string.
	///----------------------------------------------------------------------------------------------------
	static std::string GetThreadDescription()
	{
		std::string result;

		/* Looked up at runtime: older Windows and Wine versions lack it. */
		using GETTHREADDESCRIPTION = HRESULT(WINAPI*)(HANDLE, PWSTR*);
		static const GETTHREADDESCRIPTION s_GetThreadDescription = reinterpret_cast<GETTHREADDESCRIPTION>(
			GetProcAddress(GetModuleHandleA("kernel32.dll"), "GetThreadDescription")
		);

		PWSTR description = nullptr;

		if (s_GetThreadDescription && SUCCEEDED(s_GetThreadDescription(GetCurrentThread(), &description)) && description)
		{
			for (const wchar_t* c = description; *c; c++)
			{
				result.push_back(*c < 128 ? static_cast<char>(*c) : '?');
			}

			LocalFree(description);
		}

		return result;
	}

	///----------------------------------------------------------------------------------------------------
	/// Summary_t Struct
	/// 	What GetStats reads of one marker, summed over the threads it is shown for.
	///----------------------------------------------------------------------------------------------------
	struct CProfiler::Summary_t
	{
		struct Bucket_t
		{
			int64_t  Epoch      = -1;
			uint32_t Count      = 0;
			int64_t  TotalNs    = 0;
			int64_t  SelfNs     = 0;
			int64_t  MaxNs      = 0;
			uint64_t SelfCycles = 0;
		};

		EMarkerType                            Type        = EMarkerType::Scope;
		uint32_t                               ThreadId    = 0;
		std::string                            Thread;
		uint32_t                               ThreadCount = 0;
		std::array<Bucket_t, PROFILER_BUCKETS> Buckets{};
		std::array<uint32_t, PROFILER_BINS>    Bins{};
		uint64_t                               Count      = 0;
		int64_t                                TotalNs    = 0;
		int64_t                                SelfNs     = 0;
		uint64_t                               Cycles     = 0;
		uint64_t                               SelfCycles = 0;
		int64_t                                LastNs     = 0;

		///----------------------------------------------------------------------------------------------------
		/// Add:
		/// 	Adds the calls of aMarker, expired to the current window.
		///----------------------------------------------------------------------------------------------------
		void Add(const Marker_t& aMarker)
		{
			for (size_t i = 0; i < PROFILER_BUCKETS; i++)
			{
				const CProfiler::Bucket_t& source = aMarker.Buckets[i];
				Bucket_t&                  target = this->Buckets[i];

				if (source.Count == 0) { continue; }

				if (target.Epoch != source.Epoch)
				{
					target       = Bucket_t{};
					target.Epoch = source.Epoch;
				}

				target.Count      += source.Count;
				target.TotalNs    += source.TotalNs;
				target.SelfNs     += source.SelfNs;
				target.MaxNs       = (std::max)(target.MaxNs, source.MaxNs);
				target.SelfCycles += source.SelfCycles;
			}

			for (size_t bin = 0; bin < PROFILER_BINS; bin++)
			{
				this->Bins[bin] += aMarker.Bins[bin];
			}

			this->Count      += aMarker.Count;
			this->TotalNs    += aMarker.TotalNs;
			this->SelfNs     += aMarker.SelfNs;
			this->Cycles     += aMarker.Cycles;
			this->SelfCycles += aMarker.SelfCycles;
			this->LastNs      = aMarker.LastNs;
			this->Type        = aMarker.Type;
			this->ThreadCount++;
		}
	};

	/*static*/ CProfiler* CProfiler::Get()
	{
		return s_Profiler.load(std::memory_order_acquire);
	}

	CProfiler::CProfiler(bool aEnabled)
		: Enabled(aEnabled)
		, Generation(++s_Generation)
		, StartTime(std::chrono::steady_clock::now())
		, StartTsc(__rdtsc())
	{
		/* Wine and older systems may not count the cycles of threads. */
		ULONG64 cycles = 0;
		this->IsCpuTimeAvailable = QueryThreadCycleTime(GetCurrentThread(), &cycles) && cycles > 0;

		CProfiler* expected = nullptr;
		const bool isFirst = s_Profiler.compare_exchange_strong(expected, this, std::memory_order_acq_rel);
		assert(isFirst);
		(void)isFirst;
	}

	CProfiler::~CProfiler()
	{
		CProfiler* expected = this;
		s_Profiler.compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel);
	}

	bool CProfiler::IsEnabled() const
	{
		return this->Enabled.load(std::memory_order_relaxed);
	}

	bool CProfiler::HasCpuTime() const
	{
		return this->IsCpuTimeAvailable;
	}

	void CProfiler::Interval(std::string_view aPath)
	{
		if (!this->IsEnabled() || aPath.empty()) { return; }

		const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

		Thread_t* thread = this->GetThread();
		Marker_t* marker = GetMarker(thread, aPath, EMarkerType::Interval);

		const std::chrono::steady_clock::time_point last = marker->LastInterval;
		marker->LastInterval = now;

		/* The first call only starts the first interval. */
		if (last != std::chrono::steady_clock::time_point{})
		{
			const int64_t ns = ToNs(now - last);
			Record(thread, marker, now, ns, ns, 0, 0);
		}
	}

	std::vector<MarkerStats_t> CProfiler::GetStats()
	{
		const std::chrono::steady_clock::time_point now   = std::chrono::steady_clock::now();
		const int64_t                               epoch = GetEpoch(now);

		/* Thread cycles count at the rate of the time stamp counter. */
		const uint64_t tsc         = __rdtsc() - this->StartTsc;
		const double   nsPerCycle  = tsc > 0 ? static_cast<double>(ToNs(now - this->StartTime)) / static_cast<double>(tsc) : 0.0;

		std::vector<Thread_t*> threads;

		{
			const std::lock_guard<std::mutex> lock(this->ThreadsMutex);

			threads.reserve(this->Threads.size());

			for (const std::unique_ptr<Thread_t>& thread : this->Threads)
			{
				threads.push_back(thread.get());
			}
		}

		std::vector<MarkerStats_t>                       result;
		std::map<std::string, Summary_t, std::less<>>    undeclared; /* By path. */

		for (Thread_t* thread : threads)
		{
			const std::lock_guard<std::mutex> lock(thread->Mutex);

			for (auto& [path, marker] : thread->Markers)
			{
				/* Expired first, so the sums and every kept bucket belong to the current window. */
				for (Bucket_t& bucket : marker.Buckets)
				{
					if (bucket.Epoch != -1 && bucket.Epoch <= epoch - static_cast<int64_t>(PROFILER_BUCKETS))
					{
						Expire(marker, bucket);
					}
				}

				if (!marker.IsCalled) { continue; }

				if (thread->IsDeclared)
				{
					Summary_t summary;
					summary.ThreadId = thread->ThreadId;
					summary.Thread   = thread->Name;
					summary.Add(marker);

					result.push_back(ToStats(summary, path, nsPerCycle));
				}
				else
				{
					undeclared[path].Add(marker);
				}
			}
		}

		for (const auto& [path, summary] : undeclared)
		{
			result.push_back(ToStats(summary, path, nsPerCycle));
		}

		return result;
	}

	/*static*/ MarkerStats_t CProfiler::ToStats(const Summary_t& aSummary, std::string_view aPath, double aNsPerCycle)
	{
		const int64_t epoch = GetEpoch(std::chrono::steady_clock::now());

		MarkerStats_t stats;
		stats.Path        = aPath;
		stats.Type        = aSummary.Type;
		stats.Thread      = aSummary.Thread;
		stats.ThreadId    = aSummary.ThreadId;
		stats.ThreadCount = aSummary.ThreadCount;
		stats.LastMs      = ToMs(aSummary.LastNs);
		stats.Calls       = aSummary.Count;
		stats.Histogram   = aSummary.Bins;

		int64_t maxNs = 0;

		for (size_t i = 0; i < PROFILER_BUCKETS; i++)
		{
			const int64_t              bucketEpoch = epoch - static_cast<int64_t>(PROFILER_BUCKETS - 1 - i);
			const Summary_t::Bucket_t& bucket      = aSummary.Buckets[static_cast<size_t>(bucketEpoch) % PROFILER_BUCKETS];

			if (bucket.Epoch != bucketEpoch || bucket.Count == 0) { continue; }

			stats.AvgSeries[i]          = static_cast<float>(ToMs(bucket.TotalNs) / bucket.Count);
			stats.MaxSeries[i]          = static_cast<float>(ToMs(bucket.MaxNs));
			stats.SelfTotalSeries[i]    = static_cast<float>(ToMs(bucket.SelfNs));
			stats.SelfCpuTotalSeries[i] = static_cast<float>(bucket.SelfCycles * aNsPerCycle / 1e6);
			maxNs = (std::max)(maxNs, bucket.MaxNs);
		}

		if (aSummary.Count == 0) { return stats; }

		stats.TotalMs        = ToMs(aSummary.TotalNs);
		stats.SelfTotalMs    = ToMs(aSummary.SelfNs);
		stats.AvgMs          = ToMs(aSummary.TotalNs) / aSummary.Count;
		stats.SelfAvgMs      = ToMs(aSummary.SelfNs) / aSummary.Count;
		stats.MaxMs          = ToMs(maxNs);
		stats.CpuTotalMs     = aSummary.Cycles * aNsPerCycle / 1e6;
		stats.SelfCpuTotalMs = aSummary.SelfCycles * aNsPerCycle / 1e6;
		stats.CpuAvgMs       = stats.CpuTotalMs / aSummary.Count;

		/* Within one bin, so up to a fifth too high; never above the slowest call. */
		const uint64_t target = (aSummary.Count * 95 + 99) / 100;
		uint64_t       seen   = 0;

		for (size_t bin = 0; bin < PROFILER_BINS; bin++)
		{
			seen += aSummary.Bins[bin];

			if (seen >= target)
			{
				stats.P95Ms = (std::min)(GetBinUpperMs(bin), stats.MaxMs);
				break;
			}
		}

		return stats;
	}

	double CProfiler::GetWindowSeconds() const
	{
		const double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - this->StartTime).count();
		return (std::min)(elapsed, static_cast<double>(PROFILER_WINDOW.count()));
	}

	CProfiler::Thread_t* CProfiler::GetThread()
	{
		if (CurrentGeneration == this->Generation) { return CurrentThread; }

		std::unique_ptr<Thread_t> thread = std::make_unique<Thread_t>();
		thread->ThreadId   = GetCurrentThreadId();
		thread->IsDeclared = s_IsThreadDeclared;
		thread->Name       = s_ThreadName;

		CurrentThread     = thread.get();
		CurrentGeneration = this->Generation;

		const std::lock_guard<std::mutex> lock(this->ThreadsMutex);
		this->Threads.push_back(std::move(thread));

		return CurrentThread;
	}

	/*static*/ CProfiler::Marker_t* CProfiler::GetMarker(Thread_t* aThread, std::string_view aPath, EMarkerType aType)
	{
		/* Only this thread changes the map, so it is searched without the mutex. */
		auto it = aThread->Markers.find(aPath);

		if (it == aThread->Markers.end())
		{
			const std::lock_guard<std::mutex> lock(aThread->Mutex);
			it = aThread->Markers.try_emplace(std::string(aPath)).first;
			it->second.Type = aType;
		}

		/* One name measures one thing; mixing a scope and an interval would mix their statistics. */
		assert(it->second.Type == aType);

		return &it->second;
	}

	/*static*/ void CProfiler::Record(Thread_t* aThread, Marker_t* aMarker, std::chrono::steady_clock::time_point aEnd, int64_t aNs, int64_t aSelfNs, uint64_t aCycles, uint64_t aSelfCycles)
	{
		const int64_t epoch = GetEpoch(aEnd);
		const size_t  bin   = GetBin(aNs);

		const std::lock_guard<std::mutex> lock(aThread->Mutex);

		Bucket_t& bucket = aMarker->Buckets[static_cast<size_t>(epoch) % PROFILER_BUCKETS];

		/* A slot is reused one window later, so what it holds has left the window. */
		if (bucket.Epoch != epoch)
		{
			Expire(*aMarker, bucket);
			bucket.Epoch = epoch;
		}

		bucket.Count++;
		bucket.TotalNs    += aNs;
		bucket.SelfNs     += aSelfNs;
		bucket.MaxNs       = (std::max)(bucket.MaxNs, aNs);
		bucket.Cycles     += aCycles;
		bucket.SelfCycles += aSelfCycles;
		bucket.Bins[bin]++;

		aMarker->Count++;
		aMarker->TotalNs    += aNs;
		aMarker->SelfNs     += aSelfNs;
		aMarker->Cycles     += aCycles;
		aMarker->SelfCycles += aSelfCycles;
		aMarker->Bins[bin]++;

		aMarker->LastNs   = aNs;
		aMarker->IsCalled = true;
	}

	/*static*/ void CProfiler::Expire(Marker_t& aMarker, Bucket_t& aBucket)
	{
		if (aBucket.Count > 0)
		{
			aMarker.Count      -= aBucket.Count;
			aMarker.TotalNs    -= aBucket.TotalNs;
			aMarker.SelfNs     -= aBucket.SelfNs;
			aMarker.Cycles     -= aBucket.Cycles;
			aMarker.SelfCycles -= aBucket.SelfCycles;

			for (size_t bin = 0; bin < PROFILER_BINS; bin++)
			{
				aMarker.Bins[bin] -= aBucket.Bins[bin];
			}
		}

		aBucket = Bucket_t{};
	}

	void CProfileScope::Begin(std::string_view aName)
	{
		CProfiler* profiler = CProfiler::Get();

		if (this->Marker || !profiler || !profiler->IsEnabled() || aName.empty()) { return; }

		this->Thread     = profiler->GetThread();
		this->Marker     = CProfiler::GetMarker(this->Thread, aName, EMarkerType::Scope);
		this->Generation = profiler->Generation;

		this->Parent   = s_CurrentScope;
		s_CurrentScope = this;

		if (profiler->IsCpuTimeAvailable)
		{
			this->StartCycles = GetThreadCycles();
		}

		this->Start = std::chrono::steady_clock::now();
	}

	CProfileScope::~CProfileScope()
	{
		if (!this->Marker) { return; }

		const std::chrono::steady_clock::time_point end    = std::chrono::steady_clock::now();
		const int64_t                               ns     = ToNs(end - this->Start);
		const uint64_t                              cycles = this->StartCycles > 0 ? GetThreadCycles() - this->StartCycles : 0;

		s_CurrentScope = this->Parent;

		if (this->Parent)
		{
			this->Parent->ChildNs     += ns;
			this->Parent->ChildCycles += cycles;
		}

		/* The marker belongs to the profiler it began in, which may have been destroyed meanwhile. */
		CProfiler* profiler = CProfiler::Get();

		if (profiler && profiler->Generation == this->Generation)
		{
			CProfiler::Record(
				this->Thread,
				this->Marker,
				end,
				ns,
				(std::max)(ns - this->ChildNs, int64_t{ 0 }),
				cycles,
				cycles > this->ChildCycles ? cycles - this->ChildCycles : 0
			);
		}
	}

	bool IsEnabled()
	{
		CProfiler* profiler = CProfiler::Get();
		return profiler && profiler->IsEnabled();
	}

	void Begin(std::string_view aName)
	{
		std::unique_ptr<CProfileScope> scope = std::make_unique<CProfileScope>();
		scope->Begin(aName);

		if (scope->Marker)
		{
			s_Begun.push_back(std::move(scope));
		}
	}

	void End(std::string_view aName)
	{
		if (s_Begun.empty()) { return; }

		CProfileScope* innermost = s_Begun.back().get();

		/* Ending anything but the innermost open call would break the nesting of the calls around it. */
		auto it = innermost->Thread->Markers.find(aName);

		if (innermost != s_CurrentScope || it == innermost->Thread->Markers.end() || &it->second != innermost->Marker)
		{
			assert(!"PROFILE_END does not match the innermost open call.");
			return;
		}

		s_Begun.pop_back();
	}

	void Interval(std::string_view aName)
	{
		if (CProfiler* profiler = CProfiler::Get())
		{
			profiler->Interval(aName);
		}
	}

	void NameThread(std::string_view aName)
	{
		if (s_IsThreadDeclared) { return; }

		/* The thread's own description wins. */
		s_ThreadName       = GetThreadDescription();
		s_IsThreadDeclared = true;

		if (s_ThreadName.empty())
		{
			s_ThreadName.assign(aName);
		}

		/* Its calls so far count as calls of the declared thread. */
		if (CProfiler* profiler = CProfiler::Get(); profiler && CProfiler::CurrentGeneration == profiler->Generation)
		{
			const std::lock_guard<std::mutex> lock(CProfiler::CurrentThread->Mutex);
			CProfiler::CurrentThread->IsDeclared = true;
			CProfiler::CurrentThread->Name       = s_ThreadName;
		}
	}
}
