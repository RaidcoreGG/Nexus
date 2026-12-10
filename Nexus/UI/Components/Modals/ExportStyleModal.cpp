///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExportStyleModal.cpp
/// Description  :  Modal for style exports.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ExportStyleModal.h"

#include "imgui/imgui.h"

#include "Core/Platform/Common/File.h"
#include "Core/Logging/LogApi.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	CExportStyleModal::CExportStyleModal(const std::filesystem::path& aDirectory)
		: Directory(aDirectory)
	{
		this->SetID("ExportStyleModal");
		this->SetDisplayName(Lang::Options::StyleSavePresetTitle);
		this->Data = {};
		memset(this->PathBuffer, 0, sizeof(this->PathBuffer));
	}

	void CExportStyleModal::RenderContent()
	{
		if (ImGui::InputTextWithHint("##InputFilename", Lang::Options::StyleEditor::Name.Text(), this->PathBuffer, sizeof(this->PathBuffer)))
		{
			this->Path = this->Directory / this->PathBuffer;
			this->Path += ".imstyle180";
		}

		if (std::filesystem::exists(this->Path))
		{
			ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.f, 0.f, 1.f));
			ImGui::TextWrapped(Lang::Options::StyleEditor::Overwrite.Text(), this->PathBuffer);
			ImGui::PopStyleColor();
		}

		if (ImGui::Button(Lang::Common::Save.Text()))
		{
			this->SetResult(UI::EModalResult::OK);
		}

		ImGui::SameLine();

		if (ImGui::Button(Lang::Common::Cancel.Text()))
		{
			this->SetResult(UI::EModalResult::Cancel);
		}
	}

	void CExportStyleModal::OnClosing()
	{
		switch (this->GetResult())
		{
			case UI::EModalResult::OK:
			{
				try
				{
					if (!Core::WriteFileAtomic(this->Path, this->Data))
					{
						/* Signal failure, to keep the modal open. */
						this->SetResult(UI::EModalResult::None);
						break;
					}

					this->ClearData();
				}
				catch (...)
				{
					Core::LogWarning("UI Context", "Error saving stylesheet.");

					/* Signal failure, to keep the modal open. */
					this->SetResult(UI::EModalResult::None);
				}
				break;
			}
			case UI::EModalResult::Cancel:
			{
				this->ClearData();
				break;
			}
		}
	}

	void CExportStyleModal::Open(const std::string& aBase64Style, UI::ModalResultHandler aOnResult)
	{
		this->Data = aBase64Style;

		this->OpenModal(std::move(aOnResult));
	}

	void CExportStyleModal::ClearData()
	{
		/* Reset data. */
		this->Data.clear();
		memset(this->PathBuffer, 0, sizeof(this->PathBuffer));
		this->Path.clear();
	}
}
