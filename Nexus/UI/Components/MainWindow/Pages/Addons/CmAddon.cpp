///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CmAddon.cpp
/// Description  :  Context menu for addons.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CmAddon.h"

#include "imgui/imgui.h"

#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Components/Modals/UninstallConfirmationModal.h"
#include "CtlAddonToggle.h"

namespace Raidcore::UI
{
	CAddonContextMenu::CAddonContextMenu(GW2::CConfigMgr* aConfigMgr, UI::CUninstallConfirmationModal* aUninstall, UI::ModalResultHandler aOnUninstallResult)
	{
		this->ConfigMgr         = aConfigMgr;
		this->Uninstall         = aUninstall;
		this->OnUninstallResult = std::move(aOnUninstallResult);
	}

	void CAddonContextMenu::RenderContent()
	{
		if (this->Addon)
		{
			if (this->Addon->SupportsLoading())
			{
				if (!this->Addon->IsVersionDisabled())
				{
					GW2::Config_t* config = this->Addon->GetConfig();

					if (config && ImGui::Selectable(Lang::Addons::DisableUntilUpdate.Text()))
					{
						config->DisableVersion = this->Addon->GetMD5().string();
						this->ConfigMgr->SaveConfigs();
						this->Addon->Unload();
					}
				}

				if (!this->CanUpdate)
				{
					/* NOP */
				}
				else if (this->Addon->IsUpdateAvailable())
				{
					if (ImGui::Selectable(Lang::Addons::Update.Text()))
					{
						this->Addon->Update();
					}
				}
				else
				{
					if (this->Addon->IsCheckingForUpdates())
					{
						ImGui::Selectable(Lang::Addons::CheckingForUpdates.Text(), false, ImGuiSelectableFlags_Disabled);
					}
					else if (ImGui::Selectable(Lang::Addons::CheckForUpdates.Text()))
					{
						this->Addon->CheckUpdate();
					}
				}

				ImGui::Separator();
			}

			if (ImGui::Selectable(Lang::Addons::Uninstall.Text()))
			{
				this->Uninstall->Open(this->Addon->GetName(), this->Addon->GetLocation(), this->OnUninstallResult);
			}
		}
	}

	void CAddonContextMenu::SetContent(AddonListing_t& aAddonData)
	{
		this->Addon     = aAddonData.Addon;
		this->CanUpdate = aAddonData.CanUpdate();
		this->OpenContextMenu();
	}

	void CAddonContextMenu::ReleaseAddon(const Engine::IAddon* aAddon)
	{
		if (this->Addon == aAddon)
		{
			this->Addon = nullptr;
		}
	}
}
