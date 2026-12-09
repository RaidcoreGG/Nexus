///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BindSetterModal.cpp
/// Description  :  Modal for InputBind setter.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "BindSetterModal.h"

#include "Engine/Inputs/InputBinds/IbApi.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Services/Binds/BindText.h"

namespace Raidcore::UI
{
	CBindSetterModal::CBindSetterModal(Engine::Input::CInputBindApi* aInputBindApi, UI::CLocalization* aLanguage)
	{
		this->InputBindApi = aInputBindApi;
		this->Language     = aLanguage;

		this->SetID("BindSetterModal");
		this->SetDisplayName(Lang::Binds::SetKeybind);
	}

	void CBindSetterModal::RenderContent()
	{
		Engine::Input::CInputBindApi* ibapi = this->InputBindApi;

		this->Capture = ibapi->GetCapture();

		/* Display current bind text, if no capture yet. */
		if (this->Capture == Engine::Input::Bind_t{})
		{
			ImGui::Text(this->PreviousBindText.c_str());
		}
		else
		{
			ImGui::Text(IBToString(this->Capture, true).c_str());
		}

		if (this->Type == UI::EBindEditType::Nexus)
		{
			this->BindConflict = ibapi->IsInUse(this->Capture);

			if (!this->BindConflict.empty() && this->BindConflict != this->NexusBindID)
			{
				ImGui::TextColored(ImVec4(255, 0, 0, 255), (Lang::Binds::WillOverwrite.Text() + this->BindConflict + ".").c_str());
			}
		}

		/* Unbind */
		if (ImGui::Button(Lang::Binds::Unbind.Text()))
		{
			this->SetResult(UI::EModalResult::Secondary);
		}

		ImGui::SameLine();

		/* Accept */
		if (ImGui::Button(Lang::Common::Accept.Text()))
		{
			this->SetResult(UI::EModalResult::Primary);
		}

		ImGui::SameLine();

		/* Cancel */
		if (ImGui::Button(Lang::Common::Cancel.Text()))
		{
			this->SetResult(UI::EModalResult::Cancel);
		}
	}

	void CBindSetterModal::OnOpening()
	{
		Engine::Input::CInputBindApi* ibapi = this->InputBindApi;

		/* Fetch display text. */
		switch (this->Type)
		{
			case UI::EBindEditType::Nexus:
			{
				const Engine::Input::Bind_t* ib = ibapi->Get(this->NexusBindID);

				assert(ib != nullptr);

				this->PreviousBindText = IBToString(*ib, true);
				break;
			}
			case UI::EBindEditType::Custom:
			{
				this->PreviousBindText = IBToString(this->CustomBind, true);
				break;
			}
		}

		ibapi->StartCapturing();
	}

	void CBindSetterModal::OnClosing()
	{
		Engine::Input::CInputBindApi* ibapi = this->InputBindApi;
		ibapi->EndCapturing();

		switch (this->GetResult())
		{
			/* New bind. */
			case UI::EModalResult::Primary:
			{
				switch (this->Type)
				{
					case UI::EBindEditType::Nexus:
					{
						if (!this->BindConflict.empty())
						{
							/* unset the bind that's currently using this wombo combo */
							ibapi->Set(this->BindConflict, Engine::Input::Bind_t{});
						}

						ibapi->Set(this->NexusBindID, this->Capture);
						break;
					}
					case UI::EBindEditType::Custom:
					{
						this->CustomApply(this->Capture);
						break;
					}
				}

				break;
			}
			/* Unbind. */
			case UI::EModalResult::Secondary:
			{
				switch (this->Type)
				{
					case UI::EBindEditType::Nexus:
					{
						ibapi->Set(this->NexusBindID, Engine::Input::Bind_t{});
						break;
					}
					case UI::EBindEditType::Custom:
					{
						this->CustomApply(Engine::Input::Bind_t{});
						break;
					}
				}

				break;
			}
		}

		/* Reset data. */
		this->Type = UI::EBindEditType::None;
		this->NexusBindID.clear();
		this->CustomName.clear();
		this->CustomBind = {};
		this->CustomApply = nullptr;
		this->PreviousBindText.clear();
		this->Capture = {};
		this->BindConflict.clear();
	}

	void CBindSetterModal::Open(std::string aBindIdentifier, UI::ModalResultHandler aOnResult)
	{
		assert(this->Type == UI::EBindEditType::None);

		this->Type = UI::EBindEditType::Nexus;
		this->NexusBindID = aBindIdentifier;

		this->SetTitle();

		this->OpenModal(std::move(aOnResult));
	}

	void CBindSetterModal::Open(std::string aDisplayName, const Engine::Input::Bind_t& aCurrent, std::function<void(const Engine::Input::Bind_t&)> aApply, UI::ModalResultHandler aOnResult)
	{
		assert(this->Type == UI::EBindEditType::None);

		this->Type        = UI::EBindEditType::Custom;
		this->CustomName  = std::move(aDisplayName);
		this->CustomBind  = aCurrent;
		this->CustomApply = std::move(aApply);

		this->SetTitle();

		this->OpenModal(std::move(aOnResult));
	}

	void CBindSetterModal::SetTitle()
	{
		UI::CLocalization* lang = this->Language;

		/* Override the title before opening the modal. */
		std::string bindName;

		switch (this->Type)
		{
			case UI::EBindEditType::Nexus:
			{
				bindName = lang->Translate(this->NexusBindID.c_str());
				break;
			}
			case UI::EBindEditType::Custom:
			{
				bindName = this->CustomName;
				break;
			}
		}

		this->SetDisplayName(Lang::Binds::SetKeybind, bindName);
	}
}
