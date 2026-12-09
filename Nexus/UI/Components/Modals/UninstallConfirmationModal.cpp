///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UninstallConfirmationModal.cpp
/// Description  :  Modal for addon uninstall confirmation.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "UninstallConfirmationModal.h"

#include "Engine/Loader/Loader.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	CUninstallConfirmationModal::CUninstallConfirmationModal(Engine::CLoader* aLoader)
	{
		this->Loader = aLoader;

		this->SetID("UninstallConfirmationModal");
		this->SetDisplayName(Lang::Addons::UninstallConfirm);
	}

	void CUninstallConfirmationModal::RenderContent()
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

	void CUninstallConfirmationModal::OnClosing()
	{
		Engine::CLoader* loader = this->Loader;

		switch (this->GetResult())
		{
			case UI::EModalResult::OK:
			{
				loader->UninstallSafe(this->Path);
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

	void CUninstallConfirmationModal::Open(std::string aName, std::filesystem::path aPath, UI::ModalResultHandler aOnResult)
	{
		this->Name = aName;
		this->Path = aPath;

		this->SetTitle();

		this->OpenModal(std::move(aOnResult));
	}

	void CUninstallConfirmationModal::SetTitle()
	{
		/* Override the title before opening the modal. */
		this->SetDisplayName(Lang::Addons::UninstallConfirm, this->Name);
	}
}
