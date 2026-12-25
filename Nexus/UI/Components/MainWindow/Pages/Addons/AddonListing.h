///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonListing.h
/// Description  :  Addon listing UI wrapper.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <unordered_map>

#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Addons/Library/LibAddon.h"
#include "UI/Services/Binds/BindsMgr.h"
#include "Core/Basics/Str.h"

namespace Raidcore::UI
{
	struct AddonListing_t
	{
		GW2::CAddon*                                            Addon;

		bool                                               HasLibDef;
		GW2::LibraryAddon_t                                     LibraryDef;
		bool                                               IsInstalling;

		std::unordered_map<std::string, UI::InputBindPacked_t> InputBinds;

		/* Unix timestamp: the library's last update if listed, else when the file last changed. 0 if unknown. */
		long long                                              LastUpdated = 0;

		/* Another installed file has the same signature and this one is not loaded; the loader refuses it. */
		bool                                                   IsDuplicate = false;

		inline std::string GetUniqueID() const
		{
			/* Installed addons by file: two files can carry the same signature (a duplicate), their rows,
			   selection and buttons must not share an id. */
			if (this->Addon)
			{
				return this->Addon->GetLocation().string();
			}

			if (this->HasLibDef)
			{
				return std::format("0x{:08X}", this->LibraryDef.Signature);
			}

			/* This should not be possible. */
			throw "Unreachable code.";
		}

		/* An extension has no update source of its own, only its library entry. */
		inline bool CanUpdate() const
		{
			return this->Addon && this->Addon->SupportsUpdates() && (this->HasLibDef || !this->Addon->IsArcExtension());
		}

		inline uint32_t GetSig() const
		{
			if (this->Addon)
			{
				return this->Addon->GetSignature();
			}

			if (this->HasLibDef)
			{
				return this->LibraryDef.Signature;
			}

			return 0;
		}

		/* Signature of the addon this one extends, 0 if none. */
		inline uint32_t GetParent() const
		{
			if (this->HasLibDef && this->LibraryDef.Parent != 0)
			{
				return this->LibraryDef.Parent;
			}

			return this->Addon && this->Addon->IsArcExtension() ? GW2::ArcDPS::SIGNATURE : 0;
		}

		inline std::string GetName() const
		{
			if (this->Addon)
			{
				return this->Addon->GetName();
			}

			if (this->HasLibDef)
			{
				return this->LibraryDef.Name;
			}

			return "";
		}

		inline std::string GetAuthor() const
		{
			if (this->Addon)
			{
				return this->Addon->GetAuthor();
			}

			if (this->HasLibDef)
			{
				return this->LibraryDef.Author;
			}

			return "";
		}

		inline std::string GetDesc() const
		{
			if (this->Addon)
			{
				return this->Addon->GetDescription();
			}

			if (this->HasLibDef)
			{
				return this->LibraryDef.Description;
			}

			return "";
		}

		inline std::string GetVersion() const
		{
			if (this->Addon)
			{
				return this->Addon->GetVersion();
			}

			return "";
		}
	};
}
