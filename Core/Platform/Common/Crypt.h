///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Crypt.h
/// Description  :  Cryptographic hashes.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

///----------------------------------------------------------------------------------------------------
/// Raidcore::Core::Crypt Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Core::Crypt
{
	///----------------------------------------------------------------------------------------------------
	/// MD5FromFile:
	/// 	Returns the 16 byte MD5 digest of a file. Empty if the file cannot be read or is empty.
	///----------------------------------------------------------------------------------------------------
	std::vector<uint8_t> MD5FromFile(const std::filesystem::path& aPath);

	///----------------------------------------------------------------------------------------------------
	/// SHA256FromFile:
	/// 	Returns the 32 byte SHA-256 digest of a file. Empty if the file cannot be read or is empty.
	///----------------------------------------------------------------------------------------------------
	std::vector<uint8_t> SHA256FromFile(const std::filesystem::path& aPath);

	///----------------------------------------------------------------------------------------------------
	/// ToHex:
	/// 	Returns the digest as lowercase hex string.
	///----------------------------------------------------------------------------------------------------
	std::string ToHex(const std::vector<uint8_t>& aDigest);
}
