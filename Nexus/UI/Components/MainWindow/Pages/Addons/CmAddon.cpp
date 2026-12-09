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
		if (this->Data->Addon)
		{
			if (this->Data->Addon->SupportsLoading())
			{
				if (!this->Data->Addon->IsVersionDisabled())
				{
					GW2::Config_t* config = this->Data->Addon->GetConfig();

					if (config && ImGui::Selectable(Lang::Addons::DisableUntilUpdate.Text()))
					{
						config->DisableVersion = this->Data->Addon->GetMD5().string();
						this->ConfigMgr->SaveConfigs();
						this->Data->Addon->Unload();
					}
				}

				if (this->Data->Addon->IsUpdateAvailable())
				{
					if (ImGui::Selectable(Lang::Addons::Update.Text()))
					{
						this->Data->Addon->Update();
					}
				}
				else
				{
					if (this->Data->Addon->IsCheckingForUpdates())
					{
						ImGui::Selectable(Lang::Addons::CheckingForUpdates.Text(), false, ImGuiSelectableFlags_Disabled);
					}
					else if (ImGui::Selectable(Lang::Addons::CheckForUpdates.Text()))
					{
						this->Data->Addon->CheckUpdate();
					}
				}

				ImGui::Separator();
			}

			if (ImGui::Selectable(Lang::Addons::Uninstall.Text()))
			{
				this->Uninstall->Open(this->Data->GetName(), this->Data->Addon->GetLocation(), this->OnUninstallResult);
			}
		}
	}

	void CAddonContextMenu::SetContent(AddonListing_t& aAddonData)
	{
		this->Data = &aAddonData;
		this->OpenContextMenu();
	}
}
