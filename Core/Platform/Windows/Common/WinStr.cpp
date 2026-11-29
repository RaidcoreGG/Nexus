///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WinStr.cpp
/// Description  :  Windows implementation of the string encoding conversions in Core/Basics/Str.h.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Core/Basics/Str.h"

#include <windows.h>

namespace Raidcore::Core::Str
{
	static std::string FromWide(const std::wstring& aWString, UINT aCodePage)
	{
		if (aWString.empty())
		{
			return std::string();
		}

		int sz = WideCharToMultiByte(aCodePage, 0, aWString.data(), static_cast<int>(aWString.length()), nullptr, 0, nullptr, nullptr);
		std::string str(sz, 0);
		WideCharToMultiByte(aCodePage, 0, aWString.data(), static_cast<int>(aWString.length()), str.data(), sz, nullptr, nullptr);
		return str;
	}

	static std::wstring ToWide(const std::string& aString, UINT aCodePage)
	{
		if (aString.empty())
		{
			return std::wstring();
		}

		int sz = MultiByteToWideChar(aCodePage, 0, aString.data(), static_cast<int>(aString.length()), nullptr, 0);
		std::wstring str(sz, 0);
		MultiByteToWideChar(aCodePage, 0, aString.data(), static_cast<int>(aString.length()), str.data(), sz);
		return str;
	}

	std::string ToString(const std::wstring& aWString)
	{
		return FromWide(aWString, CP_UTF8);
	}

	std::wstring ToWString(const std::string& aString)
	{
		return ToWide(aString, CP_UTF8);
	}

	std::string ConvertMBToUTF8(const std::string& aString)
	{
		return FromWide(ToWide(aString, CP_ACP), CP_UTF8);
	}
}
