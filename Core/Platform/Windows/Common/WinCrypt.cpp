///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  WinCrypt.cpp
/// Description  :  Windows implementation of Core/Platform/Common/Crypt.h using BCrypt.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Core/Platform/Common/Crypt.h"

#include <fstream>
#include <windows.h>
#include <bcrypt.h>

namespace Raidcore::Core::Crypt
{
	static std::vector<uint8_t> HashFile(const std::filesystem::path& aPath, LPCWSTR aAlgorithm, size_t aDigestLength)
	{
		std::ifstream file(aPath, std::ios::binary);
		if (!file)
		{
			return {};
		}

		BCRYPT_ALG_HANDLE alg = nullptr;
		if (!BCRYPT_SUCCESS(BCryptOpenAlgorithmProvider(&alg, aAlgorithm, nullptr, 0)))
		{
			return {};
		}

		BCRYPT_HASH_HANDLE hash = nullptr;
		if (!BCRYPT_SUCCESS(BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0)))
		{
			BCryptCloseAlgorithmProvider(alg, 0);
			return {};
		}

		std::vector<uint8_t> digest;
		std::vector<char>    buffer(64 * 1024);
		bool                 ok    = true;
		size_t               total = 0;

		while (ok && file)
		{
			file.read(buffer.data(), buffer.size());
			ULONG read = static_cast<ULONG>(file.gcount());
			if (read == 0)
			{
				break;
			}

			total += read;
			ok = BCRYPT_SUCCESS(BCryptHashData(hash, reinterpret_cast<PUCHAR>(buffer.data()), read, 0));
		}

		if (ok && !file.bad() && total > 0)
		{
			digest.resize(aDigestLength);
			if (!BCRYPT_SUCCESS(BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0)))
			{
				digest.clear();
			}
		}

		BCryptDestroyHash(hash);
		BCryptCloseAlgorithmProvider(alg, 0);

		return digest;
	}

	std::vector<uint8_t> MD5FromFile(const std::filesystem::path& aPath)
	{
		return HashFile(aPath, BCRYPT_MD5_ALGORITHM, 16);
	}

	std::vector<uint8_t> SHA256FromFile(const std::filesystem::path& aPath)
	{
		return HashFile(aPath, BCRYPT_SHA256_ALGORITHM, 32);
	}

	std::string ToHex(const std::vector<uint8_t>& aDigest)
	{
		static constexpr char digits[] = "0123456789abcdef";

		std::string hex;
		hex.reserve(aDigest.size() * 2);

		for (uint8_t byte : aDigest)
		{
			hex += digits[byte >> 4];
			hex += digits[byte & 0x0F];
		}

		return hex;
	}
}
