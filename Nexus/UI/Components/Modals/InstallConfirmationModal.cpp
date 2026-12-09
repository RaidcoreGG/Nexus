///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  InstallConfirmationModal.cpp
/// Description  :  Modal for addon install confirmation with its dependencies.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "InstallConfirmationModal.h"

#include "imgui/imgui.h"

#include "Host/GW2/Addons/Library/LibManager.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	CInstallConfirmationModal::CInstallConfirmationModal(GW2::CLibraryMgr* aLibrary)
	{
		this->Library = aLibrary;

		this->SetID("InstallConfirmationModal");
		this->SetDisplayName(Lang::Library::InstallConfirm);
	}

	void CInstallConfirmationModal::RenderContent()
	{
		if (!this->Required.empty())
		{
			ImGui::TextUnformatted(Lang::Library::InstallRequires.Text());

			for (const InstallDependency_t& dep : this->Required)
			{
				ImGui::BulletText("%s", dep.Name.c_str());

				if (!dep.IsListed)
				{
					ImGui::SameLine();
					ImGui::TextDisabled("%s", Lang::Library::NotInLibrary.Text());
				}
			}

			ImGui::Spacing();
		}

		if (!this->Optional.empty())
		{
			ImGui::TextUnformatted(Lang::Library::InstallOptional.Text());

			for (InstallDependency_t& dep : this->Optional)
			{
				ImGui::PushID(static_cast<int>(dep.Signature));
				ImGui::Checkbox(dep.Name.c_str(), &dep.IsSelected);
				ImGui::PopID();
			}

			ImGui::Spacing();
		}

		/* Install */
		if (ImGui::Button(Lang::Library::Install.Text()))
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

	void CInstallConfirmationModal::OnClosing()
	{
		if (this->GetResult() == UI::EModalResult::OK)
		{
			/* Dependencies first, so the addon finds them when it loads. */
			std::vector<uint32_t> signatures;

			for (const InstallDependency_t& dep : this->Required)
			{
				if (dep.IsListed) { signatures.push_back(dep.Signature); }
			}

			for (const InstallDependency_t& dep : this->Optional)
			{
				if (dep.IsListed && dep.IsSelected) { signatures.push_back(dep.Signature); }
			}

			signatures.push_back(this->Signature);

			this->Library->Install(signatures);
		}

		this->Signature = 0;
		this->Name.clear();
		this->Required.clear();
		this->Optional.clear();
	}

	void CInstallConfirmationModal::Open(
		uint32_t                         aSignature,
		std::string                      aName,
		std::vector<InstallDependency_t> aRequired,
		std::vector<InstallDependency_t> aOptional,
		UI::ModalResultHandler           aOnResult
	)
	{
		this->Signature = aSignature;
		this->Name      = aName;
		this->Required  = std::move(aRequired);
		this->Optional  = std::move(aOptional);

		this->SetDisplayName(Lang::Library::InstallConfirm, this->Name);

		this->OpenModal(std::move(aOnResult));
	}
}
