///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsPopulate.cpp
/// Description  :  Collects, filters and sorts the listings of the addons window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Addons.h"

#include <format>
#include <shellapi.h>
#include <unordered_set>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"
#include "imgui/imgui_extensions.h"

#include "AddonsCommon.h"
#include "Core/Basics/Str.h"
#include "CtlAddonToggle.h"
#include "Host/GW2/Addons/Library/LibAddon.h"
#include "Engine/Loader/Loader.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Addons/Library/LibManager.h"
#include "UI/Services/Render/RenderMgr.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	void CAddonsPage::PopulateAddons()
	{
		this->Addons.clear();

		Engine::CLoader*  loader = this->Loader;
		GW2::CLibraryMgr* libMgr = this->Library;

		const EAddonsFilterFlags filter = this->Filter.Get();

		for (Engine::IAddon* addon : loader->GetAddons())
		{
			AddonListing_t addonlisting{};
			addonlisting.Addon = dynamic_cast<GW2::CAddon*>(addon);

			this->Addons.push_back(addonlisting);

			if (this->HasContent && this->ContentID == addonlisting.GetUniqueID())
			{
				this->SetContent(addonlisting);
			}
		}

		std::vector<GW2::LibraryAddon_t> library    = libMgr->GetLibrary();
		std::vector<GW2::LibraryAddon_t> extensions = libMgr->GetExtensions(GW2::ArcDPS::SIGNATURE);

		library.insert(library.end(), std::make_move_iterator(extensions.begin()), std::make_move_iterator(extensions.end()));

		this->HasLibrary = !library.empty();
		this->LibraryEntries.clear();
		this->Categories = libMgr->GetCategories();

		for (const GW2::LibraryAddon_t& libaddon : library)
		{
			this->LibraryEntries.emplace(libaddon.Signature, libaddon);
		}

		for (GW2::LibraryAddon_t& libaddon : library)
		{
			bool installed = false;

			for (AddonListing_t& addonlisting : this->Addons)
			{
				if (addonlisting.GetSig() == libaddon.Signature)
				{
					installed = true;
					addonlisting.HasLibDef = true;
					addonlisting.LibraryDef = libaddon;
				}
			}

			if (!installed)
			{
				AddonListing_t addonlisting{};
				addonlisting.HasLibDef = true;
				addonlisting.LibraryDef = libaddon;
				this->Addons.push_back(addonlisting);
			}
		}

		const EAddonsPage tab = this->Page;

		/* Drop the other page's entries, so the count only sees this page. */
		std::erase_if(this->Addons, [this, tab](const AddonListing_t& aListing)
		{
			return tab == EAddonsPage::Installed
				? !aListing.Addon
				: (aListing.Addon || !aListing.HasLibDef || aListing.LibraryDef.IsArcDpsExtension() != this->IsShowingExtensions);
		});

		this->AddonsAmtUnfiltered = static_cast<uint32_t>(this->Addons.size());

		/* Counted from this page's entries: the API's counts include addons that are already installed. */
		this->CategoryCounts.clear();

		for (const AddonListing_t& listing : this->Addons)
		{
			for (const std::string& tag : listing.LibraryDef.Tags)
			{
				this->CategoryCounts[tag]++;
			}
		}

		/* Duplicates, as CAddon::LoadInternal judges them: another file with the same signature exists.
		   A loaded copy keeps running, so only copies that are not loaded are marked. */
		std::unordered_map<uint32_t, int> signatureCounts;

		for (const AddonListing_t& listing : this->Addons)
		{
			if (listing.Addon && listing.Addon->GetSignature() != 0)
			{
				signatureCounts[static_cast<uint32_t>(listing.Addon->GetSignature())]++;
			}
		}

		for (AddonListing_t& listing : this->Addons)
		{
			listing.IsDuplicate = listing.Addon
				&& !listing.Addon->IsLoaded()
				&& signatureCounts[static_cast<uint32_t>(listing.Addon->GetSignature())] > 1;
		}

		/* Last update for the Updated column: the listed release, else the file on disk. */
		for (AddonListing_t& listing : this->Addons)
		{
			if (listing.HasLibDef && listing.LibraryDef.LastUpdated > 0)
			{
				listing.LastUpdated = listing.LibraryDef.LastUpdated;
			}
			else if (listing.Addon)
			{
				std::error_code ec;
				std::filesystem::file_time_type writeTime = std::filesystem::last_write_time(listing.Addon->GetLocation(), ec);

				if (!ec)
				{
					listing.LastUpdated = std::chrono::duration_cast<std::chrono::seconds>(
						std::chrono::clock_cast<std::chrono::system_clock>(writeTime).time_since_epoch()
					).count();
				}
			}
		}

		/* Neither state selected means a filter stored from before the tabs, show both. */
		const EAddonsFilterFlags installedFilter = (filter & FILTER_INSTALLED) == EAddonsFilterFlags::None
			? FILTER_INSTALLED
			: (filter & FILTER_INSTALLED);

		const std::pair<GW2::ELibraryClassification, EClassificationFilter> classificationFilters[] =
		{
			{ GW2::ELibraryClassification::MacroUsage,   this->FilterMacros.Get()       },
			{ GW2::ELibraryClassification::MemoryAccess, this->FilterMemoryAccess.Get() },
			{ GW2::ELibraryClassification::GenAIUsage,   this->FilterGenAI.Get()        },
			{ GW2::ELibraryClassification::Modification, this->FilterModification.Get() }
		};

		for (auto it = this->Addons.begin(); it != this->Addons.end();)
		{
			bool matchesFilter = true;

			if (tab == EAddonsPage::Installed)
			{
				bool isLoaded = it->Addon->IsLoaded();

				matchesFilter = isLoaded
					? (installedFilter & EAddonsFilterFlags::ShowEnabled) == EAddonsFilterFlags::ShowEnabled
					: (installedFilter & EAddonsFilterFlags::ShowDisabled) == EAddonsFilterFlags::ShowDisabled;
			}
			else
			{
				if (!this->IsShowingExtensions && !this->CategoryExcluded.empty())
				{
					matchesFilter = std::any_of(it->LibraryDef.Tags.begin(), it->LibraryDef.Tags.end(), [this](const std::string& aTag)
					{
						return !this->CategoryExcluded.contains(aTag);
					});
				}

				for (const auto& [flag, mode] : classificationFilters)
				{
					bool hasFlag = it->LibraryDef.HasClassification(flag);

					if ((mode == EClassificationFilter::Hide && hasFlag) || (mode == EClassificationFilter::Only && !hasFlag))
					{
						matchesFilter = false;
					}
				}
			}

			if (!matchesFilter)
			{
				it = this->Addons.erase(it);
			}
			else if (!this->SearchTerm.empty() &&
				!(Core::Str::Contains(Core::Str::ToLower(it->GetName()), this->SearchTerm) ||
				Core::Str::Contains(Core::Str::ToLower(it->GetDesc()), this->SearchTerm) ||
				Core::Str::Contains(Core::Str::ToLower(it->GetAuthor()), this->SearchTerm)))
			{
				/* Term matches name or description or author -> Filter */
				it = this->Addons.erase(it);
			}
			else
			{
				/* Continue to next addon listing. */
				it++;
			}
		}

		const EAddonsColumn column     = this->SortColumn.Get();
		const bool          descending = this->SortDescending.Get();

		/* Loaded, then not loaded, then disabled until update, then duplicates and load errors. */
		auto statusRank = [](const AddonListing_t& aListing)
		{
			if (!aListing.Addon)                     { return 4; }
			if (aListing.Addon->IsLoaded())          { return 0; }
			if (aListing.IsDuplicate)                { return 3; }
			if (aListing.Addon->GetLoadError() != GW2::ELoadError::None) { return 3; }
			if (aListing.Addon->IsVersionDisabled()) { return 2; }
			return 1;
		};

		/* Three-way comparison by the sort column, ascending. */
		auto compare = [&](const AddonListing_t& lhs, const AddonListing_t& rhs) -> int
		{
			auto threeWay = [](auto a, auto b) { return a < b ? -1 : (b < a ? 1 : 0); };

			switch (column)
			{
				case EAddonsColumn::Status:    { return threeWay(statusRank(lhs), statusRank(rhs)); }
				case EAddonsColumn::Downloads: { return threeWay(lhs.LibraryDef.DownloadCount, rhs.LibraryDef.DownloadCount); }
				case EAddonsColumn::Updated:   { return threeWay(lhs.LastUpdated, rhs.LastUpdated); }
				case EAddonsColumn::Added:     { return threeWay(lhs.LibraryDef.CreationDate, rhs.LibraryDef.CreationDate); }
				default:                       { return threeWay(Core::Str::ToLower(lhs.GetName()), Core::Str::ToLower(rhs.GetName())); }
			}
		};

		std::stable_sort(this->Addons.begin(), this->Addons.end(), [&](const AddonListing_t& lhs, const AddonListing_t& rhs)
		{
			/* Favorites stay on top of the installed addons, whatever the sort. */
			if (tab == EAddonsPage::Installed)
			{
				GW2::Config_t* lhsConfig = lhs.Addon->GetConfig();
				GW2::Config_t* rhsConfig = rhs.Addon->GetConfig();

				bool lhsFavorite = lhsConfig && lhsConfig->IsFavorite;
				bool rhsFavorite = rhsConfig && rhsConfig->IsFavorite;

				if (lhsFavorite != rhsFavorite)
				{
					return lhsFavorite;
				}
			}

			int result = compare(lhs, rhs);

			if (result != 0)
			{
				return descending ? result > 0 : result < 0;
			}

			return Core::Str::ToLower(lhs.GetName()) < Core::Str::ToLower(rhs.GetName());
		});
	}
}
