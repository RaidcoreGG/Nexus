///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Time.cpp
/// Description  :  Timestamps and calendar helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Time.h"

#include <chrono>

namespace Raidcore::Core::Time
{
	long long GetTimestamp()
	{
		return std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
	}

	long long GetTimestampMs()
	{
		return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
	}

	int GetMilliseconds()
	{
		return static_cast<int>(GetTimestampMs() % 1000);
	}
}
