///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Path.h
/// Description  :  Path helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace Raidcore::Core
{
	///----------------------------------------------------------------------------------------------------
	/// HasExtension:
	/// 	Returns true if the path has the given extension, ignoring ASCII case.
	///----------------------------------------------------------------------------------------------------
	inline bool HasExtension(const std::filesystem::path& aPath, std::wstring_view aExtension)
	{
		const std::wstring ext = aPath.extension().native();
		if (ext.size() != aExtension.size()) { return false; }

		for (size_t i = 0; i < ext.size(); i++)
		{
			wchar_t a = ext[i];
			wchar_t b = aExtension[i];
			if (a >= L'A' && a <= L'Z') { a += L'a' - L'A'; }
			if (b >= L'A' && b <= L'Z') { b += L'a' - L'A'; }
			if (a != b) { return false; }
		}

		return true;
	}

	///----------------------------------------------------------------------------------------------------
	/// HasExtension:
	/// 	Returns true if the UTF-8 filename ends with the given extension, ignoring ASCII case.
	///----------------------------------------------------------------------------------------------------
	inline bool HasExtension(std::string_view aFilename, std::string_view aExtension)
	{
		if (aExtension.size() > aFilename.size()) { return false; }

		std::string_view tail = aFilename.substr(aFilename.size() - aExtension.size());
		for (size_t i = 0; i < tail.size(); i++)
		{
			char a = tail[i];
			char b = aExtension[i];
			if (a >= 'A' && a <= 'Z') { a += 'a' - 'A'; }
			if (b >= 'A' && b <= 'Z') { b += 'a' - 'A'; }
			if (a != b) { return false; }
		}

		return true;
	}

	///----------------------------------------------------------------------------------------------------
	/// GetUnusedPath:
	/// 	Returns aPath if it does not exist, otherwise the first free "stem1.ext", "stem2.ext", ...
	///----------------------------------------------------------------------------------------------------
	std::filesystem::path GetUnusedPath(const std::filesystem::path& aPath);
}
