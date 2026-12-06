///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Addons.h
/// Description  :  Contains the content of the addons window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <windows.h>

#include "imgui/imgui.h"

#include "Services/Preferences/PrefSetting.h"
#include "Host/GW2/Addons/AddNotify.h"
#include "AddonListing.h"
#include "CmAddon.h"
#include "InstallConfirmationModal.h"
#include "LoadConfirmationModal.h"
#include "UI/Controls/CtlSubWindow.h"
#include "UI/Widgets/MainWindow/Binds/BindSetterModal.h"
#include "UninstallConfirmationModal.h"

namespace Raidcore::UI
{
	enum class EAddonsFilterFlags
	{
		None,
		ShowEnabled          = 1 << 0,
		ShowDisabled         = 1 << 1,
		ShowDownloadable     = 1 << 2   /* Ignored, the library is its own tab. Kept so stored values stay valid. */
	};
	DEFINE_ENUM_FLAG_OPERATORS(EAddonsFilterFlags)

	constexpr EAddonsFilterFlags FILTER_INSTALLED
		= EAddonsFilterFlags::ShowEnabled
		| EAddonsFilterFlags::ShowDisabled;

	///----------------------------------------------------------------------------------------------------
	/// EAddonsPage Enumeration
	/// 	Which addons a CAddonsWindow lists: the installed ones or the library.
	///----------------------------------------------------------------------------------------------------
	enum class EAddonsPage
	{
		Installed,
		Library
	};

	///----------------------------------------------------------------------------------------------------
	/// EAddonsColumn Enumeration
	/// 	Column ids of the addon tables, stored as the sort column. Do not renumber.
	///----------------------------------------------------------------------------------------------------
	enum class EAddonsColumn : int
	{
		Status,
		Name,
		Version,
		Downloads,
		Updated,
		Added,
		Action
	};

	///----------------------------------------------------------------------------------------------------
	/// EClassificationFilter Enumeration
	/// 	How the library treats addons with a classification, as on the website. Stored, do not renumber.
	///----------------------------------------------------------------------------------------------------
	enum class EClassificationFilter : int
	{
		Any,
		Hide,
		Only
	};

	constexpr const char* ADDON_POLICY_URL = "https://raidcore.gg/gw2/addon-policy";

	class CAddonsWindow : public UI::ISubWindow, public GW2::IAddonStateNotifyHandler
	{
		public:
		CAddonsWindow(EAddonsPage aPage);
		~CAddonsWindow();
		void Invalidate() override;

		void Invalidate(signed int aAddonID);

		void OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature) override;

		void OnAddonCheckedAndUpdated(uint32_t aSignature, bool aIsUpdated) override;

		private:
		/* Declared first: the settings below take their keys from it. */
		const EAddonsPage           Page;

		std::string                 SearchBuffer = std::string(400, '\0');
		ImVec2                      FilterBarSize  = ImVec2(0, 1); /* Height measured each frame; 0 would fill the page. */
		ImVec2                      ActionsBarSize = ImVec2(0, 1);

		CBindSetterModal            BindSetterModal;
		CUninstallConfirmationModal UninstallConfirmationModal;
		CLoadConfirmationModal      LoadConfirmationModal;
		CInstallConfirmationModal   InstallConfirmationModal;
		CAddonContextMenu           AddonContextMenu{ &this->UninstallConfirmationModal };

		std::string                 SearchTerm;
		std::vector<AddonListing_t> Addons;
		uint32_t                    AddonsAmtUnfiltered;

		/* Library lookups, refreshed by PopulateAddons. */
		bool                                                    HasLibrary = false;
		std::vector<GW2::LibraryCategory_t>                     Categories;
		std::unordered_map<uint32_t, GW2::LibraryAddon_t>       LibraryEntries;

		std::unordered_set<std::string>                         CategoryExcluded; /* Hidden categories, none means all are shown. */
		std::unordered_map<std::string, int>                    CategoryCounts; /* Of this page's addons, before filtering. */
		std::string                                             SelectedID;

		/* The selected installed addon with its binds and options, for its configuration. */
		std::mutex                  Mutex;
		bool                        HasContent = false;
		AddonListing_t              AddonData = {};

		/* By value: AddonData.Addon dangles once its addon is destroyed, and state notifies come from addon threads. */
		std::string                 ContentID;
		uint32_t                    ContentSig = 0;

		/* The "Check for Updates" run of all addons. Finished by addon threads. */
		std::mutex                       UpdateCheckMutex;
		std::unordered_multiset<uint32_t> UpdateCheckPending; /* Signatures whose check has not finished. */
		uint32_t                         UpdateCheckUpdated = 0;
		std::atomic<bool>                IsCheckingUpdates  = false;

		void SetContent(AddonListing_t& aAddonData);
		void ClearContent();

		///----------------------------------------------------------------------------------------------------
		/// CheckAllForUpdates:
		/// 	Checks every addon for an update and applies the found ones, reported by one alert at the end.
		///----------------------------------------------------------------------------------------------------
		void CheckAllForUpdates();

		///----------------------------------------------------------------------------------------------------
		/// FinishUpdateCheck:
		/// 	Alerts the result once no check is pending. Caller holds UpdateCheckMutex.
		///----------------------------------------------------------------------------------------------------
		void FinishUpdateCheck();

		///----------------------------------------------------------------------------------------------------
		/// RenderSortBar:
		/// 	Renders the sort options of the page, click the active one to reverse it.
		///----------------------------------------------------------------------------------------------------
		void RenderSortBar();

		///----------------------------------------------------------------------------------------------------
		/// RenderLibraryCard:
		/// 	Renders a library addon as a card: name, version, classification, author, downloads, last update,
		/// 	description, install and more info.
		///----------------------------------------------------------------------------------------------------
		void RenderLibraryCard(AddonListing_t& aAddonData, float aWidth);

		///----------------------------------------------------------------------------------------------------
		/// RenderSideList:
		/// 	Renders the installed addons as a short list to select from.
		///----------------------------------------------------------------------------------------------------
		void RenderSideList();

		///----------------------------------------------------------------------------------------------------
		/// RenderDetails:
		/// 	Renders the page of the selected installed addon: header with actions, badges and links, then
		/// 	tabs for general info and management, the addon's own settings and its keybinds.
		///----------------------------------------------------------------------------------------------------
		void RenderDetails();

		///----------------------------------------------------------------------------------------------------
		/// RenderBadges:
		/// 	Renders the state and classification badges of an addon in one row, nothing if there are none.
		///----------------------------------------------------------------------------------------------------
		void RenderBadges(const AddonListing_t& aAddonData);

		///----------------------------------------------------------------------------------------------------
		/// RenderMeta:
		/// 	Renders download count and last update of an addon, one line each.
		///----------------------------------------------------------------------------------------------------
		void RenderMeta(const AddonListing_t& aAddonData);

		///----------------------------------------------------------------------------------------------------
		/// RenderPrimaryAction:
		/// 	Renders the load/unload or install button of an addon, nothing if it has none.
		///----------------------------------------------------------------------------------------------------
		void RenderPrimaryAction(AddonListing_t& aAddonData, float aWidth);

		///----------------------------------------------------------------------------------------------------
		/// FindSelected:
		/// 	Returns the listing of the selected addon in the shown lists, nullptr if it is not shown.
		///----------------------------------------------------------------------------------------------------
		AddonListing_t* FindSelected();

		///----------------------------------------------------------------------------------------------------
		/// RenderGeneralTab:
		/// 	Renders the general tab of an installed addon: description, dependencies and management
		/// 	(update mode, pre-releases, disable until update, uninstall).
		///----------------------------------------------------------------------------------------------------
		void RenderGeneralTab(AddonListing_t& aListing);

		///----------------------------------------------------------------------------------------------------
		/// RenderLibraryFilters:
		/// 	Renders the filter panel of the library: a category checklist with toggle all, the description
		/// 	of a single shown category, and any/hide/only per classification.
		///----------------------------------------------------------------------------------------------------
		void RenderLibraryFilters();

		///----------------------------------------------------------------------------------------------------
		/// GetRequiredDependencies:
		/// 	Returns the localized "Requires: ..." text, empty if the addon has no required dependencies.
		///----------------------------------------------------------------------------------------------------
		std::string GetRequiredDependencies(const GW2::LibraryAddon_t& aLibraryDef) const;

		///----------------------------------------------------------------------------------------------------
		/// RequestInstall:
		/// 	Installs the addon, or asks first if it has dependencies that are not installed.
		///----------------------------------------------------------------------------------------------------
		void RequestInstall(const GW2::LibraryAddon_t& aLibraryDef);

		void RenderContent() override;

		///----------------------------------------------------------------------------------------------------
		/// RenderFilterBar:
		/// 	Renders the filter bar of the addons window.
		///		aSize parameter is modified to dynamically adjust to window height.
		///----------------------------------------------------------------------------------------------------
		void RenderFilterBar(ImVec2& aSize);

		///----------------------------------------------------------------------------------------------------
		/// RenderBody:
		/// 	Renders the addons table and the pane of the selected addon.
		///----------------------------------------------------------------------------------------------------
		void RenderBody(ImVec2 aSize);

		///----------------------------------------------------------------------------------------------------
		/// RenderActionsBar:
		/// 	Renders the actions bar of the addons window.
		///		aSize parameter is modified to dynamically adjust to window height.
		///----------------------------------------------------------------------------------------------------
		void RenderActionsBar(ImVec2& aSize);

		void RenderSubWindows() override;
		void RenderInputBindsTable(const std::unordered_map<std::string, UI::InputBindPacked_t>& aInputBinds);

		void PopulateAddons();

		/* Declared last: they are destroyed first, before the state their change handlers touch.
		   Keyed per page, a setting key may only have one owner. */
		Services::CSetting<EAddonsFilterFlags> Filter        { this->Page == EAddonsPage::Library ? "LibraryFilters" : "AddonFilters", FILTER_INSTALLED, [this](const EAddonsFilterFlags&)
		{
			this->Invalidate();
			this->ClearContent();
		} };
		Services::CSetting<EAddonsColumn>      SortColumn    {
			this->Page == EAddonsPage::Library ? "AddonsLibrarySortColumn" : "AddonsInstalledSortColumn",
			this->Page == EAddonsPage::Library ? EAddonsColumn::Downloads : EAddonsColumn::Name
		};
		Services::CSetting<bool>               SortDescending{
			this->Page == EAddonsPage::Library ? "AddonsLibrarySortDescending" : "AddonsInstalledSortDescending",
			this->Page == EAddonsPage::Library
		};
		Services::CSetting<EClassificationFilter> FilterMacros      { this->Page == EAddonsPage::Library ? "LibraryFilterMacros"       : "AddonsFilterMacros",       EClassificationFilter::Any, [this](const EClassificationFilter&) { this->Invalidate(); } };
		Services::CSetting<EClassificationFilter> FilterMemoryAccess{ this->Page == EAddonsPage::Library ? "LibraryFilterMemoryAccess" : "AddonsFilterMemoryAccess", EClassificationFilter::Any, [this](const EClassificationFilter&) { this->Invalidate(); } };
		Services::CSetting<EClassificationFilter> FilterGenAI       { this->Page == EAddonsPage::Library ? "LibraryFilterGenAI"        : "AddonsFilterGenAI",        EClassificationFilter::Any, [this](const EClassificationFilter&) { this->Invalidate(); } };
	};
}
