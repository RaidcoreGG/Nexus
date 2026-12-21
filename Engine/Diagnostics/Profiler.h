///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Profiler.h
/// Description  :  Contains the profiler, which measures the time of each call per marker.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

///----------------------------------------------------------------------------------------------------
/// PROFILE_SCOPE:
/// 	Measures from here to the end of the enclosing scope as a call of the marker aName, e.g.
/// 	"Render/Window". aName is only evaluated while profiling; an empty name measures nothing.
///----------------------------------------------------------------------------------------------------
#define PROFILE_SCOPE(aName) \
	Raidcore::Engine::Diagnostics::CProfileScope PROFILE_CONCAT(profileScope_, __LINE__); \
	if (Raidcore::Engine::Diagnostics::IsEnabled()) { PROFILE_CONCAT(profileScope_, __LINE__).Begin(aName); }

///----------------------------------------------------------------------------------------------------
/// PROFILE_BEGIN:
/// 	Starts a call of the marker aName on this thread, ended by PROFILE_END with the same name.
///----------------------------------------------------------------------------------------------------
#define PROFILE_BEGIN(aName) \
	do { if (Raidcore::Engine::Diagnostics::IsEnabled()) { Raidcore::Engine::Diagnostics::Begin(aName); } } while (false)

///----------------------------------------------------------------------------------------------------
/// PROFILE_END:
/// 	Ends the innermost call of aName started by PROFILE_BEGIN on this thread. Ignored if that is not
/// 	the innermost open call.
///----------------------------------------------------------------------------------------------------
#define PROFILE_END(aName) \
	do { if (Raidcore::Engine::Diagnostics::IsEnabled()) { Raidcore::Engine::Diagnostics::End(aName); } } while (false)

///----------------------------------------------------------------------------------------------------
/// PROFILE_INTERVAL:
/// 	Records the time since the last call on this thread as a call of the marker aName, e.g. once per
/// 	frame.
///----------------------------------------------------------------------------------------------------
#define PROFILE_INTERVAL(aName) \
	do { if (Raidcore::Engine::Diagnostics::IsEnabled()) { Raidcore::Engine::Diagnostics::Interval(aName); } } while (false)

///----------------------------------------------------------------------------------------------------
/// PROFILE_THREAD:
/// 	Keeps the markers of this thread apart from those of other threads, under the thread description
/// 	or otherwise aName. Markers of undeclared threads are merged across them.
///----------------------------------------------------------------------------------------------------
#define PROFILE_THREAD(aName) \
	do { if (Raidcore::Engine::Diagnostics::IsEnabled()) { Raidcore::Engine::Diagnostics::NameThread(aName); } } while (false)

#define PROFILE_CONCAT_INNER(a, b) a##b
#define PROFILE_CONCAT(a, b) PROFILE_CONCAT_INNER(a, b)

namespace Raidcore::Engine::Diagnostics
{
	/* Calls older than the window no longer count. */
	constexpr std::chrono::seconds PROFILER_WINDOW{ 60 };

	/* The window is kept in buckets of equal time, which are also the points of the series. */
	constexpr size_t PROFILER_BUCKETS = 120;
	constexpr std::chrono::milliseconds PROFILER_BUCKET = std::chrono::milliseconds{ PROFILER_WINDOW } / PROFILER_BUCKETS;

	/* Histogram bins: below 100 ns, then four per doubling up to about 5.7 s. */
	constexpr size_t PROFILER_BINS = 104;

	constexpr char PROFILER_SEPARATOR = '/';

	///----------------------------------------------------------------------------------------------------
	/// EMarkerType Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EMarkerType
	{
		Scope,    /* A duration: PROFILE_SCOPE, PROFILE_BEGIN and PROFILE_END. */
		Interval  /* The time between two calls: PROFILE_INTERVAL. Has no self or CPU time. */
	};

	///----------------------------------------------------------------------------------------------------
	/// MarkerStats_t Struct
	/// 	Calls of one marker on one declared thread, or on all others, over the window. Self time excludes
	/// 	the scopes nested in it. CPU time is the time the thread ran, without waiting; 0 if unavailable.
	///----------------------------------------------------------------------------------------------------
	struct MarkerStats_t
	{
		std::string                           Path;
		EMarkerType                           Type        = EMarkerType::Scope;
		std::string                           Thread;          /* Empty unless the thread was declared. */
		uint32_t                              ThreadId    = 0; /* 0 unless the thread was declared. */
		uint32_t                              ThreadCount = 0; /* Threads that called it. */
		uint64_t                              Calls       = 0; /* Within the window. */
		double                                TotalMs     = 0; /* Sum of the calls within the window. */
		double                                SelfTotalMs = 0;
		double                                AvgMs       = 0; /* Per call. */
		double                                P95Ms       = 0;
		double                                MaxMs       = 0;
		double                                LastMs      = 0;
		double                                SelfAvgMs   = 0;
		double                                CpuTotalMs     = 0;
		double                                SelfCpuTotalMs = 0;
		double                                CpuAvgMs       = 0; /* Per call. */
		std::array<float, PROFILER_BUCKETS>   AvgSeries{};     /* Per bucket, oldest first, 0 without calls. */
		std::array<float, PROFILER_BUCKETS>   MaxSeries{};
		std::array<float, PROFILER_BUCKETS>   SelfTotalSeries{}; /* Sum of the self time per bucket. */
		std::array<float, PROFILER_BUCKETS>   SelfCpuTotalSeries{};
		std::array<uint32_t, PROFILER_BINS>   Histogram{};     /* Calls per bin, see GetBinLowerMs. */
	};

	///----------------------------------------------------------------------------------------------------
	/// GetBinLowerMs:
	/// 	Returns the shortest time of a histogram bin.
	///----------------------------------------------------------------------------------------------------
	double GetBinLowerMs(size_t aBin);

	///----------------------------------------------------------------------------------------------------
	/// GetBinUpperMs:
	/// 	Returns the time that ends a histogram bin.
	///----------------------------------------------------------------------------------------------------
	double GetBinUpperMs(size_t aBin);

	///----------------------------------------------------------------------------------------------------
	/// CProfiler Class
	/// 	Keeps the calls of the last PROFILER_WINDOW per marker and declared thread. Thread safe.
	///----------------------------------------------------------------------------------------------------
	class CProfiler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns the profiler while it exists, otherwise nullptr.
		///----------------------------------------------------------------------------------------------------
		static CProfiler* Get();

		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	- aEnabled: Whether it records.
		///----------------------------------------------------------------------------------------------------
		CProfiler(bool aEnabled);

		CProfiler(CProfiler const&)      = delete;
		void operator=(CProfiler const&) = delete;

		~CProfiler();

		///----------------------------------------------------------------------------------------------------
		/// IsEnabled:
		/// 	Returns whether it records.
		///----------------------------------------------------------------------------------------------------
		bool IsEnabled() const;

		///----------------------------------------------------------------------------------------------------
		/// Interval:
		/// 	Records the time since the last call on this thread as a call of aPath, without CPU time.
		///----------------------------------------------------------------------------------------------------
		void Interval(std::string_view aPath);

		///----------------------------------------------------------------------------------------------------
		/// HasCpuTime:
		/// 	Returns whether the system reports the CPU time of threads.
		///----------------------------------------------------------------------------------------------------
		bool HasCpuTime() const;

		///----------------------------------------------------------------------------------------------------
		/// GetStats:
		/// 	Returns every marker that was ever called, per declared thread and once for all other threads.
		///----------------------------------------------------------------------------------------------------
		std::vector<MarkerStats_t> GetStats();

		///----------------------------------------------------------------------------------------------------
		/// GetWindowSeconds:
		/// 	Returns the time the window covers: the window, or the time since the profiler started.
		///----------------------------------------------------------------------------------------------------
		double GetWindowSeconds() const;

		private:
		struct Bucket_t
		{
			int64_t                             Epoch     = -1; /* Bucket number since the clock's epoch. */
			uint32_t                            Count     = 0;
			int64_t                             TotalNs   = 0;
			int64_t                             SelfNs    = 0;
			int64_t                             MaxNs     = 0;
			uint64_t                            Cycles     = 0; /* Thread cycles, see HasCpuTime. */
			uint64_t                            SelfCycles = 0;
			std::array<uint32_t, PROFILER_BINS> Bins{};
		};

		struct Marker_t
		{
			std::array<Bucket_t, PROFILER_BUCKETS> Buckets{};

			/* Sums of the buckets in the window. */
			std::array<uint32_t, PROFILER_BINS>    Bins{};
			uint64_t                               Count      = 0;
			int64_t                                TotalNs    = 0;
			int64_t                                SelfNs     = 0;
			uint64_t                               Cycles     = 0;
			uint64_t                               SelfCycles = 0;

			EMarkerType                            Type     = EMarkerType::Scope;
			int64_t                                LastNs   = 0;
			bool                                   IsCalled = false;

			/* Only used by the owning thread. */
			std::chrono::steady_clock::time_point  LastInterval{};
		};

		///----------------------------------------------------------------------------------------------------
		/// Thread_t Struct
		/// 	The markers of one thread. Only that thread adds to them, so its mutex is contended only while
		/// 	GetStats reads them.
		///----------------------------------------------------------------------------------------------------
		struct Thread_t
		{
			std::mutex                                   Mutex;
			uint32_t                                     ThreadId   = 0;
			bool                                         IsDeclared = false;
			std::string                                  Name;
			std::map<std::string, Marker_t, std::less<>> Markers; /* By path. */
		};

		struct Summary_t;

		/* The data of the calling thread in the profiler of CurrentGeneration. */
		static thread_local Thread_t* CurrentThread;
		static thread_local uint64_t  CurrentGeneration;

		std::atomic<bool>                            Enabled;
		const uint64_t                               Generation;
		const std::chrono::steady_clock::time_point  StartTime;
		const uint64_t                               StartTsc;
		bool                                         IsCpuTimeAvailable = false;

		std::mutex                                   ThreadsMutex;
		std::vector<std::unique_ptr<Thread_t>>       Threads; /* Kept after a thread ends, for its calls. */

		///----------------------------------------------------------------------------------------------------
		/// GetThread:
		/// 	Returns the markers of the calling thread, created on first use.
		///----------------------------------------------------------------------------------------------------
		Thread_t* GetThread();

		///----------------------------------------------------------------------------------------------------
		/// GetMarker:
		/// 	Returns the marker of aPath on aThread, created on first use as aType. Stays valid while the
		/// 	profiler lives. Only called by the thread aThread belongs to.
		///----------------------------------------------------------------------------------------------------
		static Marker_t* GetMarker(Thread_t* aThread, std::string_view aPath, EMarkerType aType);

		///----------------------------------------------------------------------------------------------------
		/// Record:
		/// 	Adds a call that ended at aEnd to aMarker of aThread: aNs, aSelfNs of it outside nested scopes,
		/// 	and the thread cycles aCycles and aSelfCycles.
		///----------------------------------------------------------------------------------------------------
		static void Record(Thread_t* aThread, Marker_t* aMarker, std::chrono::steady_clock::time_point aEnd, int64_t aNs, int64_t aSelfNs, uint64_t aCycles, uint64_t aSelfCycles);

		///----------------------------------------------------------------------------------------------------
		/// Expire:
		/// 	Removes aBucket from the window of aMarker and empties it. Requires the thread's mutex.
		///----------------------------------------------------------------------------------------------------
		static void Expire(Marker_t& aMarker, Bucket_t& aBucket);

		///----------------------------------------------------------------------------------------------------
		/// ToStats:
		/// 	Returns the statistics of aSummary, with aNsPerCycle to convert thread cycles.
		///----------------------------------------------------------------------------------------------------
		static MarkerStats_t ToStats(const Summary_t& aSummary, std::string_view aPath, double aNsPerCycle);

		friend class CProfileScope;
		friend void End(std::string_view aName);
		friend void NameThread(std::string_view aName);
	};

	///----------------------------------------------------------------------------------------------------
	/// CProfileScope Class
	/// 	Records its time when it ends, if it began. Use PROFILE_SCOPE.
	///----------------------------------------------------------------------------------------------------
	class CProfileScope
	{
		public:
		CProfileScope() = default;

		CProfileScope(CProfileScope const&)  = delete;
		void operator=(CProfileScope const&) = delete;

		~CProfileScope();

		///----------------------------------------------------------------------------------------------------
		/// Begin:
		/// 	Starts a call of the marker aName and becomes the innermost scope of this thread. Does nothing
		/// 	for an empty name or while not profiling.
		///----------------------------------------------------------------------------------------------------
		void Begin(std::string_view aName);

		private:
		CProfiler::Thread_t*                  Thread      = nullptr;
		CProfiler::Marker_t*                  Marker      = nullptr;
		CProfileScope*                        Parent      = nullptr;
		uint64_t                              Generation  = 0;
		std::chrono::steady_clock::time_point Start;
		uint64_t                              StartCycles = 0;
		int64_t                               ChildNs     = 0;
		uint64_t                              ChildCycles = 0;

		friend void Begin(std::string_view aName);
		friend void End(std::string_view aName);
	};

	///----------------------------------------------------------------------------------------------------
	/// IsEnabled:
	/// 	Returns whether the profiler exists and records, e.g. to skip building a marker path.
	///----------------------------------------------------------------------------------------------------
	bool IsEnabled();

	///----------------------------------------------------------------------------------------------------
	/// Begin:
	/// 	Use PROFILE_BEGIN.
	///----------------------------------------------------------------------------------------------------
	void Begin(std::string_view aName);

	///----------------------------------------------------------------------------------------------------
	/// End:
	/// 	Use PROFILE_END.
	///----------------------------------------------------------------------------------------------------
	void End(std::string_view aName);

	///----------------------------------------------------------------------------------------------------
	/// Interval:
	/// 	Use PROFILE_INTERVAL.
	///----------------------------------------------------------------------------------------------------
	void Interval(std::string_view aName);

	///----------------------------------------------------------------------------------------------------
	/// NameThread:
	/// 	Use PROFILE_THREAD.
	///----------------------------------------------------------------------------------------------------
	void NameThread(std::string_view aName);
}
