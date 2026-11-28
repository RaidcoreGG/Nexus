///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Str.cpp
/// Description  :  String helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Str.h"

#include <algorithm>
#include <cctype>
#include <format>

namespace Raidcore::Core::Str
{
	std::string Replace(const std::string& aString, const std::string& aOld, const std::string& aNew, size_t aPosition)
	{
		std::string result = aString;
		if (aOld.empty())
		{
			return result;
		}

		size_t pos = aPosition;
		while ((pos = result.find(aOld, pos)) != std::string::npos)
		{
			result.replace(pos, aOld.length(), aNew);
			pos += aNew.length();
		}

		return result;
	}

	bool Contains(const std::string& aString, const std::string& aStringFind)
	{
		return aString.find(aStringFind) != std::string::npos;
	}

	std::vector<std::string> Split(const std::string& aString, const std::string& aDelimiter, bool aKeepDelimiters)
	{
		std::vector<std::string> parts;

		size_t pos        = aString.find(aDelimiter);
		size_t initialPos = 0;

		while (pos != std::string::npos)
		{
			parts.push_back(aString.substr(initialPos, pos - initialPos));
			if (aKeepDelimiters)
			{
				parts.push_back(aDelimiter);
			}
			initialPos = pos + aDelimiter.length();

			pos = aString.find(aDelimiter, initialPos);
		}

		parts.push_back(aString.substr(initialPos, aString.length() - initialPos));

		return parts;
	}

	bool StartsWith(const std::string& aString, const std::string& aStringFind)
	{
		return aString.starts_with(aStringFind);
	}

	bool EndsWith(const std::string& aString, const std::string& aStringFind)
	{
		return aString.ends_with(aStringFind);
	}

	std::string FormatByteSize(size_t aSize)
	{
		const char* sizes[] = { "Bytes", "KB", "MB", "GB" };
		float sz = static_cast<float>(aSize);
		int order = 0;

		while (sz >= 1024 && order < 3)
		{
			order++;
			sz /= 1024;
		}

		return std::format("{:.2f} {}", sz, sizes[order]);
	}

	std::string Normalize(const std::string& aString)
	{
		std::string result;

		for (char c : aString)
		{
			if ((c >= '0' && c <= '9') ||
				(c >= 'A' && c <= 'Z') ||
				(c >= 'a' && c <= 'z'))
			{
				result += c;
			}
			else if (c == ' ')
			{
				result += '_';
			}
		}

		return result;
	}

	std::string ToLower(std::string aString)
	{
		std::transform(aString.begin(), aString.end(), aString.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return aString;
	}

	std::string ToUpper(std::string aString)
	{
		std::transform(aString.begin(), aString.end(), aString.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
		return aString;
	}
}
