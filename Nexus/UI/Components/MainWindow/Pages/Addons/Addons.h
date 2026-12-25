///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Addons.h
/// Description  :  Contains the content of the addons window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <windows.h>

#include "imgui/imgui.h"

#include "Services/Preferences/PrefSetting.h"
#include "Host/GW2/Addons/AddNotify.h"
#include "Host/GW2/Addons/Library/LibNotify.h"
#include "Engine/Inputs/InputBinds/IbNotify.h"
#include "Engine/Loader/LdrNotify.h"
#include "Engine/Diagnostics/Profiler.h"
#include "UI/Services/Alerts/AlertNotify.h"
#include "UI/Services/Localization/LoclNotify.h"
#include "AddonListing.h"
#include "CmAddon.h"
#include "UI/Components/Modals/InstallConfirmationModal.h"
#include "UI/Controls/CtlModal.h"
#include "UI/Controls/CtlPage.h"
#include "UI/Services/Render/RenderMgr.h"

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
	/// 	Which addons a CAddonsPage lists: the installed ones or the library.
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

}

namespace Raidcore::Engine
{
	class CLoader;
}

namespace Raidcore::GW2
{
	class CConfigMgr;
	class CLibraryMgr;

	namespace ArcDPS
	{
		class CArcApi;
	}
}

namespace Raidcore::UI
{
	class CFontManager;
	class CLocalization;
	class CBindsMgr;
	class CRenderMgr;
	class CBindSetterModal;
	class CInstallConfirmationModal;
	class CLoadConfirmationModal;
	class CUninstallConfirmationModal;

	///----------------------------------------------------------------------------------------------------
	/// AddonsModals_t Struct
	/// 	The modals the addons page opens.
	///----------------------------------------------------------------------------------------------------
	struct AddonsModals_t
	{
		CInstallConfirmationModal*   Install    = nullptr;
		CLoadConfirmationModal*      Load       = nullptr;
		CUninstallConfirmationModal* Uninstall  = nullptr;
		CBindSetterModal*            BindSetter = nullptr;
	};

	class CAddonsPage
		: public UI::IPage
		, public Engine::ILoaderNotifyHandler
		, public GW2::IAddonStateNotifyHandler
		, public GW2::ILibraryUpdateNotifyHandler
		, public Engine::Input::IInputBindUpdateNotifyHandler
		, public UI::ILanguageUpdateNotifyHandler
		, public UI::IAlertNotifier
	{
		public:
		CAddonsPage(
			EAddonsPage        aPage,
			Engine::CLoader*   aLoader,
			GW2::CLibraryMgr*  aLibrary,
			GW2::ArcDPS::CArcApi* aArcApi,
			GW2::CConfigMgr*   aConfigMgr,
			UI::CBindsMgr*      aBinds,
			const AddonsModals_t& aModals,
			UI::CLocalization* aLanguage,
			UI::CRenderMgr*     aRenderMgr,
			UI::CFontManager*  aFontManager,
			Engine::Diagnostics::CProfiler* aProfiler
		);
		~CAddonsPage();

		void OnAddonCreated(Engine::IAddon* aAddon) override;

		void OnAddonDestroying(Engine::IAddon* aAddon) override;

		void OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature) override;

		void OnAddonCheckedAndUpdated(uint32_t aSignature, bool aIsUpdated) override;

		void OnLibraryUpdateNotify() override;

		void OnInputBindUpdateNotify() override;

		void OnLanguageUpdateNotify() override;

		private:
		/* Declared first: the settings below take their keys from it. */
		const EAddonsPage           Page;

		Engine::CLoader*            Loader         = nullptr;
		GW2::CLibraryMgr*           Library        = nullptr;
		GW2::ArcDPS::CArcApi*       ArcApi         = nullptr;
		GW2::CConfigMgr*            ConfigMgr      = nullptr;
		UI::CBindsMgr*               Binds          = nullptr;
		AddonsModals_t              Modals         {};
		UI::CLocalization*          Language       = nullptr;
		UI::CRenderMgr*              RenderMgr = nullptr;
		UI::CFontManager*           FontManager    = nullptr;
		Engine::Diagnostics::CProfiler* Profiler   = nullptr;

		std::string                 SearchBuffer = std::string(400, '\0');
		ImVec2                      FilterBarSize  = ImVec2(0, 1); /* Height measured each frame; 0 would fill the page. */
		ImVec2                      ActionsBarSize = ImVec2(0, 1);

		CAddonContextMenu           AddonContextMenu{ this->ConfigMgr, this->Modals.Uninstall, [this](UI::EModalResult aResult) { this->OnUninstallResult(aResult); } };

		std::string                 SearchTerm;

		/* Held by Render for the whole page, so OnAddonDestroying never drops an addon the page is using. */
		std::mutex                  ListingMutex;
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
		std::atomic<bool>           IsStale{ true };
		bool                        HasContent = false;
		AddonListing_t              AddonData = {};

		/* By value: state notifies come from addon threads. */
		std::string                 ContentID;
		uint32_t                    ContentSig = 0;

		/* The markers of one addon for the profiler tab. */
		std::vector<Engine::Diagnostics::MarkerStats_t> ProfilerStats;
		std::unique_ptr<Engine::Diagnostics::MarkerStats_t> ProfilerFrame; /* The game frame, nullptr before the first one. */
		std::chrono::steady_clock::time_point ProfilerTime{};
		std::string                 ProfilerFile; /* File name of the addon ProfilerStats belongs to. */
		std::string                 ProfilerSelectedPath;
		uint32_t                    ProfilerSelectedThread = 0;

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
		/// 	tabs for general info and management, the addon's own settings, its keybinds and, while
		/// 	profiling, its times.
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
		/// RenderProfilerTab:
		/// 	Renders the time of the addon and of each of its markers. Developer tool, not translated.
		///----------------------------------------------------------------------------------------------------
		void RenderProfilerTab(GW2::CAddon* aAddon);

		///----------------------------------------------------------------------------------------------------
		/// RefreshProfiler:
		/// 	Takes new statistics of the markers of aFile at a readable rate.
		///----------------------------------------------------------------------------------------------------
		void RefreshProfiler(const std::string& aFile);

		///----------------------------------------------------------------------------------------------------
		/// RenderLibraryCategories:
		/// 	Renders the category checklist with toggle all and the description of a single shown category.
		/// 	Returns true if the shown categories changed.
		///----------------------------------------------------------------------------------------------------
		bool RenderLibraryCategories();

		///----------------------------------------------------------------------------------------------------
		/// RenderLibraryFilters:
		/// 	Renders the filter panel of the library: the categories, and any/hide/only per classification.
		///----------------------------------------------------------------------------------------------------
		void RenderLibraryFilters();

		///----------------------------------------------------------------------------------------------------
		/// GetParentName:
		/// 	Returns the name of the addon this one extends, empty if it extends none.
		///----------------------------------------------------------------------------------------------------
		std::string GetParentName(const AddonListing_t& aAddonData) const;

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

		void Render() override;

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

		///----------------------------------------------------------------------------------------------------
		/// OnUninstallResult:
		/// 	Clears the uninstalled addon from the page.
		///----------------------------------------------------------------------------------------------------
		void OnUninstallResult(UI::EModalResult aResult);

		void RenderInputBindsTable(const std::unordered_map<std::string, UI::InputBindPacked_t>& aInputBinds);

		///----------------------------------------------------------------------------------------------------
		/// FindOptionsRender:
		/// 	Returns the options callback of the addon. Only during the UI pass, which holds the render
		/// 	manager lock, so the callback cannot be removed before it is drawn.
		///----------------------------------------------------------------------------------------------------
		UI::GUI_RENDER FindOptionsRender(const Engine::IAddon* aAddon) const;

		void PopulateAddons();

		/* Declared last: they are destroyed first, before the state their change handlers touch.
		   Keyed per page, a setting key may only have one owner. */
		Services::CSetting<EAddonsFilterFlags> Filter        { this->Page == EAddonsPage::Library ? "LibraryFilters" : "AddonFilters", FILTER_INSTALLED, [this](const EAddonsFilterFlags&)
		{
			this->IsStale = true;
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
		Services::CSetting<EClassificationFilter> FilterMacros      { this->Page == EAddonsPage::Library ? "LibraryFilterMacros"       : "AddonsFilterMacros",       EClassificationFilter::Any, [this](const EClassificationFilter&) { this->IsStale = true; } };
		Services::CSetting<EClassificationFilter> FilterMemoryAccess{ this->Page == EAddonsPage::Library ? "LibraryFilterMemoryAccess" : "AddonsFilterMemoryAccess", EClassificationFilter::Any, [this](const EClassificationFilter&) { this->IsStale = true; } };
		Services::CSetting<EClassificationFilter> FilterGenAI       { this->Page == EAddonsPage::Library ? "LibraryFilterGenAI"        : "AddonsFilterGenAI",        EClassificationFilter::Any, [this](const EClassificationFilter&) { this->IsStale = true; } };
		Services::CSetting<EClassificationFilter> FilterModification{ this->Page == EAddonsPage::Library ? "LibraryFilterModification" : "AddonsFilterModification", EClassificationFilter::Any, [this](const EClassificationFilter&) { this->IsStale = true; } };
	};
}
