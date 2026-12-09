///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LoadConfirmationModal.cpp
/// Description  :  Modal for addon load confirmation.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "LoadConfirmationModal.h"

#include "Engine/Loader/Loader.h"
#include "Host/GW2/Addons/Config/CfgManager.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	CLoadConfirmationModal::CLoadConfirmationModal(Engine::CLoader* aLoader, GW2::CConfigMgr* aConfigMgr)
	{
		this->Loader    = aLoader;
		this->ConfigMgr = aConfigMgr;

		this->SetID("LoadConfirmationModal");
		this->SetDisplayName(Lang::Addons::LoadConfirm);
	}

	void CLoadConfirmationModal::RenderContent()
	{
		ImGui::Text(Lang::Common::AreYouSure.Text());

		/* Accept */
		if (ImGui::Button(Lang::Common::Accept.Text()))
		{
			this->SetResult(UI::EModalResult::OK);
		}

		ImGui::SameLine();

		/* Cancel */
		if (ImGui::Button(Lang::Common::Cancel.Text()))
		{
			this->SetResult(UI::EModalResult::Cancel);
		}
	}

	void CLoadConfirmationModal::OnClosing()
	{
		GW2::CConfigMgr* cfgmgr = this->ConfigMgr;
		Engine::CLoader* loader = this->Loader;

		switch (this->GetResult())
		{
			case UI::EModalResult::OK:
			{
				this->Config->LastGameBuild = 0;
				this->Config->LastLoadState = true;
				this->Config->DisableVersion = "";
				cfgmgr->SaveConfigs();
				loader->LoadSafe(this->Path);
				break;
			}
			case UI::EModalResult::Cancel:
			{
				break;
			}
		}

		/* Reset data. */
		this->Name.clear();
		this->Path.clear();
	}

	void CLoadConfirmationModal::Open(GW2::Config_t* aConfig, std::string aName, std::filesystem::path aPath, UI::ModalResultHandler aOnResult)
	{
		assert(aConfig != nullptr);

		this->Config = aConfig;
		this->Name = aName;
		this->Path = aPath;

		this->SetTitle();

		this->OpenModal(std::move(aOnResult));
	}

	void CLoadConfirmationModal::SetTitle()
	{
		/* Override the title before opening the modal. */
		this->SetDisplayName(Lang::Addons::LoadConfirm, this->Name);
	}
}
