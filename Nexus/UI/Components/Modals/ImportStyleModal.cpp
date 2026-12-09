///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ImportStyleModal.cpp
/// Description  :  Modal for style importing.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ImportStyleModal.h"

#include "UI/Services/Localization/LoclText.h"
#include "UI/Services/Style/StyleMgr.h"

namespace Raidcore::UI
{
	CImportStyleModal::CImportStyleModal(UI::CStyleMgr* aStyle)
	{
		this->Style = aStyle;

		this->SetID("ImportStyleModal");
		this->SetDisplayName(Lang::Options::StyleImportPresetTitle);
		memset(this->DataBuffer, 0, sizeof(this->DataBuffer));
	}

	void CImportStyleModal::RenderContent()
	{
		ImGui::InputTextWithHint("##InputStyleCode", Lang::Options::StyleEditor::Code.Text(), this->DataBuffer, sizeof(this->DataBuffer));

		if (ImGui::Button(Lang::Common::Apply.Text()))
		{
			this->SetResult(UI::EModalResult::OK);
		}

		ImGui::SameLine();

		if (ImGui::Button(Lang::Common::Cancel.Text()))
		{
			this->SetResult(UI::EModalResult::Cancel);
		}
	}

	void CImportStyleModal::OnClosing()
	{
		switch (this->GetResult())
		{
			case UI::EModalResult::OK:
			{
				this->Style->ApplyStyle(UI::EUIStyle::Code, this->DataBuffer);

				/* Reset data. */
				memset(this->DataBuffer, 0, sizeof(this->DataBuffer));
				break;
			}
			case UI::EModalResult::Cancel:
			{
				/* Reset data. */
				memset(this->DataBuffer, 0, sizeof(this->DataBuffer));
				break;
			}
		}
	}

	void CImportStyleModal::Open(UI::ModalResultHandler aOnResult)
	{
		this->OpenModal(std::move(aOnResult));
	}
}
