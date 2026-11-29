///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WinTime.cpp
/// Description  :  Windows implementation of the calendar helpers in Core/Platform/Common/Time.h.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Core/Platform/Common/Time.h"

#include <ctime>
#include <iomanip>
#include <sstream>

namespace Raidcore::Core::Time
{
	static bool ReadLocalTime(std::tm& aOut)
	{
		std::time_t t = std::time(nullptr);
		return localtime_s(&aOut, &t) == 0;
	}

	long long LastModifiedToTimestamp(const std::string& aLastModified)
	{
		std::tm tm{};
		std::istringstream ss(aLastModified);
		ss >> std::get_time(&tm, "%a, %d %b %Y %H:%M:%S GMT");
		if (ss.fail())
		{
			return -1;
		}

		std::time_t t = _mkgmtime(&tm);
		if (t == -1)
		{
			return -1;
		}

		return t;
	}

	int GetYear()
	{
		std::tm tm{};
		return ReadLocalTime(tm) ? tm.tm_year + 1900 : 0;
	}

	int GetMonth()
	{
		std::tm tm{};
		return ReadLocalTime(tm) ? tm.tm_mon + 1 : 0;
	}

	int GetDay()
	{
		std::tm tm{};
		return ReadLocalTime(tm) ? tm.tm_mday : 0;
	}

	int GetWeekday()
	{
		std::tm tm{};
		return ReadLocalTime(tm) ? tm.tm_wday : 0;
	}
}
