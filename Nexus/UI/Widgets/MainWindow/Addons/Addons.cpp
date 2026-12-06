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
#include "Host/GW2/Context.h"
#include "Host/GW2/Index/Index.h"
#include "UI/Controls/CtlBadge.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlPalette.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlSideNav.h"
#include "UI/Widgets/Alerts/Alerts.h"

namespace Raidcore::UI
{
	CAddonsWindow::CAddonsWindow(EAddonsPage aPage) : Page(aPage)
	{
		this->Name           = aPage == EAddonsPage::Library ? "Library" : "Addons";
		this->DisplayName    = aPage == EAddonsPage::Library ? Lang::Nav::Library : Lang::Nav::Addons;
		this->IconGlyph      = aPage == EAddonsPage::Library ? ICON_FA_BOX_OPEN : ICON_FA_PUZZLE_PIECE;
		this->IsHost         = true;
		this->IsAnchored     = true;

		this->Invalidate();

		this->Attach(GW2::ADDONSTATE_PRIO_ADDONSWINDOW);
	}

	CAddonsWindow::~CAddonsWindow()
	{
		this->Detach();
	}

	void CAddonsWindow::OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature)
	{
		this->Invalidate(static_cast<signed int>(aSignature));

		/* Destroying drops the queued check, it would never finish. */
		if (aState == GW2::EAddonStateNotify::Destroyed)
		{
			const std::lock_guard<std::mutex> lock(this->UpdateCheckMutex);

			auto it = this->UpdateCheckPending.find(aSignature);

			if (it != this->UpdateCheckPending.end())
			{
				this->UpdateCheckPending.erase(it);
				this->FinishUpdateCheck();
			}
		}
	}

	void CAddonsWindow::OnAddonCheckedAndUpdated(uint32_t aSignature, bool aIsUpdated)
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

	void CAddonsWindow::CheckAllForUpdates()
	{
		if (this->IsCheckingUpdates) { return; }

		Engine::CLoader* loader = GW2::CContext::GetContext()->GetLoader();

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

	void CAddonsWindow::FinishUpdateCheck()
	{
		if (!this->IsCheckingUpdates || !this->UpdateCheckPending.empty()) { return; }

		this->IsCheckingUpdates = false;

		CAlerts* alerts = GW2::CContext::GetContext()->GetUIContext()->GetAlerts();

		if (this->UpdateCheckUpdated == 0)
		{
			alerts->Notify(EAlertType::Info, Lang::Addons::AllUpToDate);
		}
		else
		{
			alerts->Notify(EAlertType::Info, Lang::Addons::UpdatedCount, " " + std::to_string(this->UpdateCheckUpdated));
		}
	}

	void CAddonsWindow::Invalidate()
	{
		this->IsInvalid = true;
	}

	void CAddonsWindow::Invalidate(signed int aAddonID)
	{
		this->IsInvalid = true;

		const std::lock_guard<std::mutex> lock(this->Mutex);

		if (this->HasContent && this->ContentSig == static_cast<uint32_t>(aAddonID))
		{
			this->AddonData.OptionsRender = nullptr;
		}
	}

	void CAddonsWindow::SetContent(AddonListing_t& aAddonData)
	{
		GW2::CContext* ctx = GW2::CContext::GetContext();
		UI::CUiContext* uictx = ctx->GetUIContext();

		std::unordered_map<std::string, UI::InputBindPacked_t> binds = uictx->GetInputBinds(aAddonData.GetName());

		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->AddonData = aAddonData;
		this->AddonData.InputBinds = std::move(binds);
		this->ContentID  = aAddonData.GetUniqueID();
		this->ContentSig = aAddonData.GetSig();
		this->HasContent = true;
	}

	void CAddonsWindow::ClearContent()
	{
		const std::lock_guard<std::mutex> lock(this->Mutex);

		this->AddonData.InputBinds.clear();
		this->ContentID.clear();
		this->ContentSig = 0;
		this->HasContent = false;
	}

	std::string CAddonsWindow::GetRequiredDependencies(const GW2::LibraryAddon_t& aLibraryDef) const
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

	void CAddonsWindow::RequestInstall(const GW2::LibraryAddon_t& aLibraryDef)
	{
		GW2::CContext*    ctx    = GW2::CContext::GetContext();
		Engine::CLoader*  loader = ctx->GetLoader();
		GW2::CLibraryMgr* libmgr = ctx->GetAddonLibrary();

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

		/* Required dependencies of required dependencies are needed as well. */
		std::vector<const GW2::LibraryAddon_t*> pending = { &aLibraryDef };

		while (!pending.empty())
		{
			const GW2::LibraryAddon_t* current = pending.back();
			pending.pop_back();

			for (const GW2::LibraryDependency_t& dep : current->Dependencies)
			{
				if (!dep.IsRequired) { continue; }
				if (!seen.insert(dep.Signature).second) { continue; }
				if (loader->IsTrackedSafe(dep.Signature)) { continue; }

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
			if (loader->IsTrackedSafe(dep.Signature)) { continue; }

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

		this->InstallConfirmationModal.SetTarget(aLibraryDef.Signature, aLibraryDef.Name, std::move(required), std::move(optional));
	}

	void CAddonsWindow::RenderContent()
	{
		if (this->IsInvalid)
		{
			static GW2::CContext* ctx = GW2::CContext::GetContext();
			static UI::CUiContext* uictx = ctx->GetUIContext();
			static UI::CEscapeClosing* escclose = uictx->GetEscapeClosingService();

			escclose->Deregister(this->GetVisibleStatePtr());
			escclose->Register(this->GetNameID().c_str(), this->GetVisibleStatePtr());

			this->PopulateAddons();

			this->IsInvalid = false;
		}

		ImVec2 region = ImGui::GetContentRegionAvail();

		ImGuiStyle& style = ImGui::GetStyle();

		if (!this->IsPoppedOut)
		{
			float btnSz = ImGui::GetFontSize() * 1.5f;
			this->FilterBarSize.x = region.x - style.ItemSpacing.x - btnSz - style.ItemSpacing.x;
		}

		this->RenderFilterBar(this->FilterBarSize);

		/* A filter change in the bar must not render the stale list this frame. */
		if (this->IsInvalid)
		{
			this->PopulateAddons();
			this->IsInvalid = false;
		}

		/* From the space actually left: the bar was drawn at last frame's height, so subtracting its new
		   one could overflow the page, show the page's scrollbar, rewrap the bar and flicker every frame. */
		float bodyHeight = ImGui::GetContentRegionAvail().y - this->ActionsBarSize.y - style.ItemSpacing.y;

		this->RenderBody(ImVec2(region.x, (std::max)(bodyHeight, 1.0f)));

		this->RenderActionsBar(this->ActionsBarSize);
	}

	void CAddonsWindow::RenderBody(ImVec2 aSize)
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

	void CAddonsWindow::RenderSubWindows()
	{
		/* Both pages have the same modals and context menu, their popup ids must not collide. */
		ImGui::PushID(this->Name.c_str());

		if (this->BindSetterModal.Render() && this->BindSetterModal.GetResult() != UI::EModalResult::None)
		{
			this->Invalidate();
		}

		if (this->UninstallConfirmationModal.Render() && this->UninstallConfirmationModal.GetResult() == UI::EModalResult::OK)
		{
			this->ClearContent();
			this->Invalidate();
		}

		if (this->LoadConfirmationModal.Render() && this->LoadConfirmationModal.GetResult() == UI::EModalResult::OK)
		{
			this->Invalidate();
		}

		this->InstallConfirmationModal.Render();

		this->AddonContextMenu.Render();

		ImGui::PopID();
	}
}
