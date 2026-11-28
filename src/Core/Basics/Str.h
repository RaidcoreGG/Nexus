///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Str.h
/// Description  :  String helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <vector>

///----------------------------------------------------------------------------------------------------
/// Raidcore::Core::Str Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Core::Str
{
	///----------------------------------------------------------------------------------------------------
	/// Replace:
	/// 	Replaces every occurrence of aOld, starting at aPosition, and returns the new string.
	///----------------------------------------------------------------------------------------------------
	std::string Replace(const std::string& aString, const std::string& aOld, const std::string& aNew, size_t aPosition = 0);

	///----------------------------------------------------------------------------------------------------
	/// Contains:
	/// 	Returns true if the string contains the given substring.
	///----------------------------------------------------------------------------------------------------
	bool Contains(const std::string& aString, const std::string& aStringFind);

	///----------------------------------------------------------------------------------------------------
	/// Split:
	/// 	Splits a string into parts.
	///----------------------------------------------------------------------------------------------------
	std::vector<std::string> Split(const std::string& aString, const std::string& aDelimiter, bool aKeepDelimiters = false);

	///----------------------------------------------------------------------------------------------------
	/// StartsWith:
	/// 	Returns true if the string starts with the given sequence.
	///----------------------------------------------------------------------------------------------------
	bool StartsWith(const std::string& aString, const std::string& aStringFind);

	///----------------------------------------------------------------------------------------------------
	/// EndsWith:
	/// 	Returns true if the string ends with the given sequence.
	///----------------------------------------------------------------------------------------------------
	bool EndsWith(const std::string& aString, const std::string& aStringFind);

	///----------------------------------------------------------------------------------------------------
	/// FormatByteSize:
	/// 	Formats a size in bytes to a display string, e.g. "1.50 MB".
	///----------------------------------------------------------------------------------------------------
	std::string FormatByteSize(size_t aSize);

	///----------------------------------------------------------------------------------------------------
	/// Normalize:
	/// 	Keeps ASCII alphanumerics, replaces spaces with underscores and drops everything else.
	///----------------------------------------------------------------------------------------------------
	std::string Normalize(const std::string& aString);

	///----------------------------------------------------------------------------------------------------
	/// ToLower:
	/// 	Returns a lowercase version of the string.
	///----------------------------------------------------------------------------------------------------
	std::string ToLower(std::string aString);

	///----------------------------------------------------------------------------------------------------
	/// ToUpper:
	/// 	Returns an uppercase version of the string.
	///----------------------------------------------------------------------------------------------------
	std::string ToUpper(std::string aString);

	///----------------------------------------------------------------------------------------------------
	/// ToString:
	/// 	Converts a wide string to UTF-8.
	///----------------------------------------------------------------------------------------------------
	std::string ToString(const std::wstring& aWString);

	///----------------------------------------------------------------------------------------------------
	/// ToWString:
	/// 	Converts a UTF-8 string to a wide string.
	///----------------------------------------------------------------------------------------------------
	std::wstring ToWString(const std::string& aString);

	///----------------------------------------------------------------------------------------------------
	/// ConvertMBToUTF8:
	/// 	Converts a string in the system code page to UTF-8.
	///----------------------------------------------------------------------------------------------------
	std::string ConvertMBToUTF8(const std::string& aString);
}
