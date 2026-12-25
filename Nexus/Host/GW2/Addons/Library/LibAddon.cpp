///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LibAddon.cpp
/// Description  :  Contains the definition for a library addon listing.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "LibAddon.h"

#include <charconv>
#include <cstdio>
#include <ctime>
#include <string_view>

#include "Core/Basics/Str.h"

namespace Raidcore::GW2
{
	template <typename T>
	static void ReadValue(const json& aJson, const char* aKey, T& aOut)
	{
		auto it = aJson.find(aKey);

		if (it == aJson.end() || it->is_null()) { return; }

		try
		{
			it->get_to(aOut);
		}
		catch (...) {}
	}

	/* Parses a hex signature like "0xFFF694D1" ("0x" optional), 0 if missing or malformed. */
	static uint32_t ReadSignature(const json& aJson, const char* aKey)
	{
		std::string str;
		ReadValue(aJson, aKey, str);

		std::string_view hex = str;

		if (hex.size() > 2 && hex[0] == '0' && (hex[1] == 'x' || hex[1] == 'X')) { hex.remove_prefix(2); }

		uint32_t signature = 0;
		auto [end, ec] = std::from_chars(hex.data(), hex.data() + hex.size(), signature, 16);

		return ec == std::errc() && end == hex.data() + hex.size() && !hex.empty() ? signature : 0;
	}

	/* Parses "YYYY-MM-DDTHH:MM:SS[.fff](Z|+HH:MM|-HH:MM)" to a unix timestamp, 0 on failure. */
	static long long ReadTimestamp(const json& aJson, const char* aKey)
	{
		std::string str;
		ReadValue(aJson, aKey, str);

		std::tm tm{};
		if (sscanf_s(str.c_str(), "%d-%d-%dT%d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday, &tm.tm_hour, &tm.tm_min, &tm.tm_sec) != 6)
		{
			return 0;
		}

		tm.tm_year -= 1900;
		tm.tm_mon  -= 1;

		long long timestamp = _mkgmtime(&tm);

		if (timestamp < 0) { return 0; }

		size_t tz = str.find_first_of("+-", 19);

		if (tz != std::string::npos)
		{
			int hours = 0;
			int minutes = 0;

			if (sscanf_s(str.c_str() + tz + 1, "%d:%d", &hours, &minutes) == 2)
			{
				long long offset = (hours * 60LL + minutes) * 60LL;
				timestamp += str[tz] == '+' ? -offset : offset;
			}
		}

		return timestamp;
	}

	LibraryRelease_t::LibraryRelease_t(const json& aJson)
	{
		ReadValue(aJson, "tag",          this->Tag);
		ReadValue(aJson, "version",      this->Version);
		ReadValue(aJson, "download_url", this->DownloadURL);
		ReadValue(aJson, "file_name",    this->FileName);
		ReadValue(aJson, "size",         this->Size);
		ReadValue(aJson, "sha256",       this->SHA256);

		this->SHA256      = Core::Str::ToLower(this->SHA256);
		this->PublishedAt = ReadTimestamp(aJson, "published_at");
	}

	LibraryAddon_t::LibraryAddon_t(const json& aJson)
	{
		this->Name        = "(null)";
		this->Author      = "(null)";
		this->Description = "(null)";
		this->DownloadURL = "(null)";

		if (!aJson.is_object()) { return; }

		this->Signature = ReadSignature(aJson, "signature");
		this->Parent    = ReadSignature(aJson, "parent");

		ReadValue(aJson, "name",        this->Name);
		ReadValue(aJson, "author",      this->Author);
		ReadValue(aJson, "description", this->Description);
		ReadValue(aJson, "download",    this->DownloadURL);
		ReadValue(aJson, "filename",    this->FriendlyFilename);
		ReadValue(aJson, "tags",        this->Tags);

		std::vector<std::string> classification;
		ReadValue(aJson, "classification", classification);

		for (const std::string& flag : classification)
		{
			if      (flag == "MacroUsage")   { this->Classification = this->Classification | ELibraryClassification::MacroUsage;   }
			else if (flag == "MemoryAccess") { this->Classification = this->Classification | ELibraryClassification::MemoryAccess; }
			else if (flag == "GenAIUsage")   { this->Classification = this->Classification | ELibraryClassification::GenAIUsage;   }
			else if (flag == "Modification") { this->Classification = this->Classification | ELibraryClassification::Modification; }
		}

		auto deps = aJson.find("dependencies");

		if (deps != aJson.end() && deps->is_array())
		{
			for (const json& dep : *deps)
			{
				if (!dep.is_object()) { continue; }

				LibraryDependency_t dependency{};
				dependency.Signature = ReadSignature(dep, "signature");

				std::string type;
				ReadValue(dep, "type", type);
				dependency.IsRequired = type == "Required";

				if (dependency.Signature != 0)
				{
					this->Dependencies.push_back(dependency);
				}
			}
		}

		auto release = aJson.find("latest_release");

		if (release != aJson.end() && release->is_object())
		{
			this->LatestRelease = LibraryRelease_t(*release);
			this->HasRelease = this->LatestRelease.IsValid();
		}

		auto prerelease = aJson.find("latest_prerelease");

		if (prerelease != aJson.end() && prerelease->is_object())
		{
			this->LatestPrerelease = LibraryRelease_t(*prerelease);
			this->HasPrerelease = this->LatestPrerelease.IsValid();
		}

		ReadValue(aJson, "download_count", this->DownloadCount);
		this->CreationDate = ReadTimestamp(aJson, "creation_date");
		this->LastUpdated  = ReadTimestamp(aJson, "last_updated");

		ReadValue(aJson, "page_url",    this->PageURL);
		ReadValue(aJson, "website_url", this->WebsiteURL);
		ReadValue(aJson, "discord_url", this->DiscordURL);
		ReadValue(aJson, "patreon_url", this->PatreonURL);
		ReadValue(aJson, "kofi_url",    this->KofiURL);
	}

	LibraryCategory_t::LibraryCategory_t(const json& aJson)
	{
		if (!aJson.is_object()) { return; }

		ReadValue(aJson, "name",        this->Name);
		ReadValue(aJson, "slug",        this->Slug);
		ReadValue(aJson, "description", this->Description);
		ReadValue(aJson, "addon_count", this->AddonCount);
		ReadValue(aJson, "page_url",    this->PageURL);

		std::string color;
		ReadValue(aJson, "color", color);

		if (color.length() == 7 && color[0] == '#')
		{
			char* end = nullptr;
			unsigned long value = strtoul(color.c_str() + 1, &end, 16);

			if (end && *end == '\0')
			{
				this->Color = static_cast<uint32_t>(value);
				this->HasColor = true;
			}
		}
	}
}
