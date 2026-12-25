///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LibAddon.h
/// Description  :  Contains the definition for a library addon listing.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#pragma warning(push, 0)
#include "Services/Json/nlohmann/json.hpp"
#pragma warning(pop)
using json = nlohmann::json;

#include "Host/GW2/ArcDPS/ArcEnum.h"

namespace Raidcore::GW2
{
	///----------------------------------------------------------------------------------------------------
	/// ELibraryClassification Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class ELibraryClassification : uint32_t
	{
		None         = 0,
		MacroUsage   = 1 << 0,
		MemoryAccess = 1 << 1,
		GenAIUsage   = 1 << 2,
		Modification = 1 << 3
	};

	inline ELibraryClassification operator|(ELibraryClassification aLhs, ELibraryClassification aRhs)
	{
		return static_cast<ELibraryClassification>(static_cast<uint32_t>(aLhs) | static_cast<uint32_t>(aRhs));
	}

	inline ELibraryClassification operator&(ELibraryClassification aLhs, ELibraryClassification aRhs)
	{
		return static_cast<ELibraryClassification>(static_cast<uint32_t>(aLhs) & static_cast<uint32_t>(aRhs));
	}

	///----------------------------------------------------------------------------------------------------
	/// LibraryRelease_t Struct
	///----------------------------------------------------------------------------------------------------
	struct LibraryRelease_t
	{
		std::string Tag         = "";
		std::string Version     = "";
		std::string DownloadURL = "";
		std::string FileName    = "";
		int64_t     Size        = 0;
		std::string SHA256      = "";      /* Lowercase hex, empty if unknown. */
		long long   PublishedAt = 0;       /* Unix timestamp, 0 if unknown. */

		LibraryRelease_t() = default;
		LibraryRelease_t(const json& aJson);

		///----------------------------------------------------------------------------------------------------
		/// IsValid:
		/// 	Returns true if the release can be installed.
		///----------------------------------------------------------------------------------------------------
		inline bool IsValid() const
		{
			return !this->DownloadURL.empty() && !this->FileName.empty();
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// LibraryDependency_t Struct
	///----------------------------------------------------------------------------------------------------
	struct LibraryDependency_t
	{
		uint32_t Signature  = 0;
		bool     IsRequired = false;
	};

	///----------------------------------------------------------------------------------------------------
	/// LibraryAddon_t Struct
	///----------------------------------------------------------------------------------------------------
	struct LibraryAddon_t
	{
		uint32_t                         Signature        = 0;
		std::string                      Name             = "";
		std::string                      Author           = "";
		std::string                      Description      = "";
		std::string                      DownloadURL      = "";      /* Release source, usually a GitHub repository. */
		std::string                      FriendlyFilename = "";

		ELibraryClassification           Classification   = ELibraryClassification::None;
		std::vector<std::string>         Tags;
		uint32_t                         Parent           = 0;       /* Signature of the addon this one extends, 0 if none. */
		std::vector<LibraryDependency_t> Dependencies;

		bool                             HasRelease       = false;
		LibraryRelease_t                 LatestRelease;
		bool                             HasPrerelease    = false;
		LibraryRelease_t                 LatestPrerelease;

		int64_t                          DownloadCount    = 0;
		long long                        CreationDate     = 0;       /* Unix timestamp, 0 if unknown. */
		long long                        LastUpdated      = 0;       /* Unix timestamp, 0 if unknown. */

		std::string                      PageURL          = "";
		std::string                      WebsiteURL       = "";
		std::string                      DiscordURL       = "";
		std::string                      PatreonURL       = "";
		std::string                      KofiURL          = "";

		LibraryAddon_t() = default;
		LibraryAddon_t(const json& aJson);

		///----------------------------------------------------------------------------------------------------
		/// HasClassification:
		/// 	Returns true if the given classification flag is set.
		///----------------------------------------------------------------------------------------------------
		inline bool HasClassification(ELibraryClassification aFlag) const
		{
			return (this->Classification & aFlag) == aFlag;
		}

		///----------------------------------------------------------------------------------------------------
		/// IsArcDpsExtension:
		/// 	Returns true if the addon extends ArcDPS, which loads it instead of Nexus.
		///----------------------------------------------------------------------------------------------------
		inline bool IsArcDpsExtension() const
		{
			return this->Parent == ArcDPS::SIGNATURE;
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// LibraryCategory_t Struct
	///----------------------------------------------------------------------------------------------------
	struct LibraryCategory_t
	{
		std::string Name        = "";
		std::string Slug        = "";
		std::string Description = "";
		uint32_t    Color       = 0;       /* 0xRRGGBB, 0 if unset. */
		bool        HasColor    = false;
		int32_t     AddonCount  = 0;
		std::string PageURL     = "";

		LibraryCategory_t() = default;
		LibraryCategory_t(const json& aJson);
	};
}
