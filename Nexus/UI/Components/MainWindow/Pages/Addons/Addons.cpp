///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Addons.cpp
/// Description  :  Contains the content of the addons window.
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
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "Host/GW2/Addons/Library/LibManager.h"
#include "Host/GW2/ArcDPS/ArcApi.h"
#include "UI/Services/Fonts/FontManager.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Services/Binds/BindsMgr.h"
#include "UI/Components/Modals/InstallConfirmationModal.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"
#include "UI/UiContext.h"

namespace Raidcore::UI
{
	CAddonsPage::CAddonsPage(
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
	)
		: Page(aPage)
		, Loader(aLoader)
		, Library(aLibrary)
		, ArcApi(aArcApi)
		, ConfigMgr(aConfigMgr)
		, Binds(aBinds)
		, Modals(aModals)
		, Language(aLanguage)
		, RenderMgr(aRenderMgr)
		, FontManager(aFontManager)
		, Profiler(aProfiler)
	{
		this->Title     = aPage == EAddonsPage::Library ? Lang::Nav::Library : Lang::Nav::Addons;
		this->IconGlyph = aPage == EAddonsPage::Library ? ICON_FA_BOX_OPEN : ICON_FA_PUZZLE_PIECE;

		/* Drops the addon before the UI waits for the frame in progress. */
		this->INotifyHandler<Engine::ILoaderNotifyHandler>::Attach<Engine::NotifyBefore<UI::CUiContext>>();
		this->INotifyHandler<GW2::IAddonStateNotifyHandler>::Attach();
		this->INotifyHandler<GW2::ILibraryUpdateNotifyHandler>::Attach();
		this->INotifyHandler<Engine::Input::IInputBindUpdateNotifyHandler>::Attach();
		this->INotifyHandler<UI::ILanguageUpdateNotifyHandler>::Attach();
	}

	CAddonsPage::~CAddonsPage()
	{
		this->INotifyHandler<UI::ILanguageUpdateNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Input::IInputBindUpdateNotifyHandler>::Detach();
		this->INotifyHandler<GW2::ILibraryUpdateNotifyHandler>::Detach();
		this->INotifyHandler<GW2::IAddonStateNotifyHandler>::Detach();
		this->INotifyHandler<Engine::ILoaderNotifyHandler>::Detach();
	}

	void CAddonsPage::OnLibraryUpdateNotify()
	{
		this->IsStale = true;
	}

	void CAddonsPage::OnInputBindUpdateNotify()
	{
		this->IsStale = true;
	}

	void CAddonsPage::OnLanguageUpdateNotify()
	{
		this->IsStale = true;
	}

	void CAddonsPage::OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature)
	{
		this->IsStale = true;
	}

	void CAddonsPage::OnAddonCreated(Engine::IAddon* aAddon)
	{
		this->IsStale = true;
	}

	void CAddonsPage::OnAddonDestroying(Engine::IAddon* aAddon)
	{
		{
			const std::lock_guard<std::mutex> listingLock(this->ListingMutex);

			std::erase_if(this->Addons, [aAddon](const AddonListing_t& aListing)
			{
				return aListing.Addon == aAddon;
			});

			this->AddonContextMenu.ReleaseAddon(aAddon);

			const std::lock_guard<std::mutex> lock(this->Mutex);

			if (this->HasContent && this->AddonData.Addon == aAddon)
			{
				this->AddonData  = {};
				this->ContentID.clear();
				this->ContentSig = 0;
				this->HasContent = false;
			}
		}

		this->IsStale = true;

		/* Destroying drops the queued check, it would never finish. */
		const std::lock_guard<std::mutex> lock(this->UpdateCheckMutex);

		auto it = this->UpdateCheckPending.find(aAddon->GetSignature());

		if (it != this->UpdateCheckPending.end())
		{
			this->UpdateCheckPending.erase(it);
			this->FinishUpdateCheck();
		}
	}

	void CAddonsPage::OnAddonCheckedAndUpdated(uint32_t aSignature, bool aIsUpdated)
	{
		const std::lock_guard<std::mutex> lock(this->UpdateCheckMutex);

		auto it = this->UpdateCheckPending.find(aSignature);

		if (it == this->UpdateCheckPending.end()) { return; }

		this->UpdateCheckPending.erase(it);

		if (aIsUpdated)
		{
			this->UpdateCheckUpdated++;
		}

		this->FinishUpdateCheck();
	}

	void CAddonsPage::CheckAllForUpdates()
	{
		if (this->IsCheckingUpdates) { return; }

		Engine::CLoader* loader = this->Loader;

		std::vector<GW2::CAddon*> addons;

		for (Engine::IAddon* base : loader->GetAddons())
		{
			GW2::CAddon* addon = dynamic_cast<GW2::CAddon*>(base);

			if (addon && addon->SupportsUpdates() && addon->GetSignature() != 0)
			{
				addons.push_back(addon);
			}
		}

		{
			const std::lock_guard<std::mutex> lock(this->UpdateCheckMutex);

			this->IsCheckingUpdates  = true;
			this->UpdateCheckUpdated = 0;
			this->UpdateCheckPending.clear();

			/* All are pending before the first check is queued, so an early finish cannot end the run. */
			for (GW2::CAddon* addon : addons)
			{
				this->UpdateCheckPending.insert(addon->GetSignature());
			}

			this->FinishUpdateCheck();
		}

		for (GW2::CAddon* addon : addons)
		{
			addon->CheckAndUpdate();
		}
	}

	void CAddonsPage::FinishUpdateCheck()
	{
		if (!this->IsCheckingUpdates || !this->UpdateCheckPending.empty()) { return; }

		this->IsCheckingUpdates = false;

		if (this->UpdateCheckUpdated == 0)
		{
			this->NotifyAlert(EAlertType::Info, Lang::Addons::AllUpToDate);
		}
		else
		{
			this->NotifyAlert(EAlertType::Info, Lang::Addons::UpdatedCount, " " + std::to_string(this->UpdateCheckUpdated));
		}
	}

	UI::GUI_RENDER CAddonsPage::FindOptionsRender(const Engine::IAddon* aAddon) const
	{
		for (UI::GUI_RENDER renderCb : this->RenderMgr->GetRenderCallbacks(ERenderType::OptionsRender))
		{
			if (this->Loader->GetOwner(renderCb) == aAddon)
			{
				return renderCb;
			}
		}

		return nullptr;
	}

	void CAddonsPage::SetContent(AddonListing_t& aAddonData)
	{
		std::unordered_map<std::string, UI::InputBindPacked_t> binds = this->Binds->GetInputBinds(aAddonData.GetName());

		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->AddonData = aAddonData;
		this->AddonData.InputBinds = std::move(binds);
		this->ContentID  = aAddonData.GetUniqueID();
		this->ContentSig = aAddonData.GetSig();
		this->HasContent = true;
	}

	void CAddonsPage::ClearContent()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->AddonData.InputBinds.clear();
		this->ContentID.clear();
		this->ContentSig = 0;
		this->HasContent = false;
	}

	std::string CAddonsPage::GetParentName(const AddonListing_t& aAddonData) const
	{
		uint32_t parent = aAddonData.GetParent();

		if (parent == 0) { return ""; }

		auto it = this->LibraryEntries.find(parent);

		if (it != this->LibraryEntries.end()) { return it->second.Name; }

		return parent == GW2::ArcDPS::SIGNATURE ? "ArcDPS" : std::format("0x{:08X}", parent);
	}

	std::string CAddonsPage::GetRequiredDependencies(const GW2::LibraryAddon_t& aLibraryDef) const
	{
		std::string names;

		for (const GW2::LibraryDependency_t& dep : aLibraryDef.Dependencies)
		{
			if (!dep.IsRequired) { continue; }

			auto it = this->LibraryEntries.find(dep.Signature);
			std::string name = it != this->LibraryEntries.end() ? it->second.Name : std::format("0x{:08X}", dep.Signature);

			names += names.empty() ? name : ", " + name;
		}

		if (names.empty()) { return names; }

		try
		{
			return std::vformat(Lang::Library::Requires.Text(), std::make_format_args(names));
		}
		catch (...)
		{
			return names;
		}
	}

	void CAddonsPage::RequestInstall(const GW2::LibraryAddon_t& aLibraryDef)
	{
		Engine::CLoader*  loader = this->Loader;
		GW2::CLibraryMgr* libmgr = this->Library;

		std::vector<InstallDependency_t> required;
		std::vector<InstallDependency_t> optional;
		std::unordered_set<uint32_t>     seen = { aLibraryDef.Signature };

		auto makeDependency = [&](uint32_t aSignature)
		{
			InstallDependency_t dep{};
			dep.Signature = aSignature;

			auto it = this->LibraryEntries.find(aSignature);
			dep.IsListed = it != this->LibraryEntries.end();
			dep.Name     = dep.IsListed ? it->second.Name : std::format("0x{:08X}", aSignature);

			return dep;
		};

		/* ArcDPS may run without being one of our addons. */
		auto isInstalled = [&](uint32_t aSignature)
		{
			return loader->IsTrackedSafe(aSignature) || (aSignature == GW2::ArcDPS::SIGNATURE && this->ArcApi->IsReady());
		};

		/* Required dependencies of required dependencies are needed as well. */
		std::vector<const GW2::LibraryAddon_t*> pending = { &aLibraryDef };

		while (!pending.empty())
		{
			const GW2::LibraryAddon_t* current = pending.back();
			pending.pop_back();

			if (current->Parent != 0 && !isInstalled(current->Parent) && seen.insert(current->Parent).second)
			{
				required.push_back(makeDependency(current->Parent));

				auto it = this->LibraryEntries.find(current->Parent);
				if (it != this->LibraryEntries.end())
				{
					pending.push_back(&it->second);
				}
			}

			for (const GW2::LibraryDependency_t& dep : current->Dependencies)
			{
				if (!dep.IsRequired) { continue; }
				if (!seen.insert(dep.Signature).second) { continue; }
				if (isInstalled(dep.Signature)) { continue; }

				required.push_back(makeDependency(dep.Signature));

				auto it = this->LibraryEntries.find(dep.Signature);
				if (it != this->LibraryEntries.end())
				{
					pending.push_back(&it->second);
				}
			}
		}

		for (const GW2::LibraryDependency_t& dep : aLibraryDef.Dependencies)
		{
			if (dep.IsRequired) { continue; }
			if (!seen.insert(dep.Signature).second) { continue; }
			if (isInstalled(dep.Signature)) { continue; }

			InstallDependency_t optionalDep = makeDependency(dep.Signature);

			/* Optional ones that cannot be installed are not worth offering. */
			if (optionalDep.IsListed)
			{
				optional.push_back(optionalDep);
			}
		}

		if (required.empty() && optional.empty())
		{
			libmgr->Install({ aLibraryDef.Signature });
			return;
		}

		this->Modals.Install->Open(aLibraryDef.Signature, aLibraryDef.Name, std::move(required), std::move(optional));
	}

	void CAddonsPage::Render()
	{
		const std::lock_guard<std::mutex> listingLock(this->ListingMutex);

		if (this->IsStale.exchange(false))
		{
			this->PopulateAddons();
		}

		ImVec2 region = ImGui::GetContentRegionAvail();

		ImGuiStyle& style = ImGui::GetStyle();

		float btnSz = ImGui::GetFontSize() * 1.5f;
		this->FilterBarSize.x = region.x - style.ItemSpacing.x - btnSz - style.ItemSpacing.x;

		this->RenderFilterBar(this->FilterBarSize);

		/* A filter change in the bar must not render the stale list this frame. */
		if (this->IsStale.exchange(false))
		{
			this->PopulateAddons();
		}

		/* From the space actually left: the bar was drawn at last frame's height, so subtracting its new
		   one could overflow the page, show the page's scrollbar, rewrap the bar and flicker every frame. */
		float bodyHeight = ImGui::GetContentRegionAvail().y - this->ActionsBarSize.y - style.ItemSpacing.y;

		this->RenderBody(ImVec2(region.x, (std::max)(bodyHeight, 1.0f)));

		this->RenderActionsBar(this->ActionsBarSize);

		/* Both pages have a context menu, a menu left open on one must not open on the other. */
		ImGui::PushID(static_cast<int>(this->Page));
		this->AddonContextMenu.Render();
		ImGui::PopID();
	}

	void CAddonsPage::RenderBody(ImVec2 aSize)
	{
		ImGuiWindowFlags bodyFlags = ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

		if (ImGui::BeginChild("Body", aSize, false, bodyFlags))
		{
			if (this->Page == EAddonsPage::Library)
			{
				ImGuiStyle& style = ImGui::GetStyle();

				float filtersWidth = ImGui::GetFontSize() * 14.f;
				float cardsWidth   = aSize.x - filtersWidth - style.ItemSpacing.x * 2.f - 1.f;

				/* Library: one card per addon, everything at a glance. The cards always reserve their
				   scrollbar, so they keep their width when the list grows past it. */
				if (ImGui::BeginChild("Cards", ImVec2(cardsWidth, aSize.y), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar))
				{
					if (this->Addons.empty())
					{
						ImVec2 textSize = ImGui::CalcTextSize(Lang::Addons::NoMatches.Text());
						ImGui::SetCursorPos(ImVec2((cardsWidth - textSize.x) / 2, (aSize.y - textSize.y) / 2));
						ImGui::TextDisabled("%s", Lang::Addons::NoMatches.Text());
					}

					float cardWidth = ImGui::GetContentRegionAvail().x;

					for (AddonListing_t& listing : this->Addons)
					{
						this->RenderLibraryCard(listing, cardWidth);
					}
				}
				ImGui::EndChild();

				ImGui::SameLine();
				ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
				ImGui::SameLine();

				if (ImGui::BeginChild("LibraryFilters", ImVec2(0, aSize.y), false, ImGuiWindowFlags_NoBackground))
				{
					this->RenderLibraryFilters();
				}
				ImGui::EndChild();
			}
			else
			{
				/* Installed: a short list to pick from and the addon's page beside it. */
				if (!this->FindSelected())
				{
					this->SelectedID = this->Addons.empty() ? "" : this->Addons.front().GetUniqueID();
				}

				float listWidth = (std::max)(aSize.x * 0.25f, ImGui::GetFontSize() * 12.f);

				if (ImGui::BeginChild("SideList", ImVec2(listWidth, aSize.y), false, ImGuiWindowFlags_NoBackground))
				{
					this->RenderSideList();
				}
				ImGui::EndChild();

				ImGui::SameLine();
				ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
				ImGui::SameLine();

				if (ImGui::BeginChild("Details", ImVec2(0, aSize.y), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysUseWindowPadding))
				{
					this->RenderDetails();
				}
				ImGui::EndChild();
			}
		}
		ImGui::EndChild();
	}

	void CAddonsPage::OnUninstallResult(UI::EModalResult aResult)
	{
		if (aResult != UI::EModalResult::OK) { return; }

		this->ClearContent();
		this->IsStale = true;
	}
}
