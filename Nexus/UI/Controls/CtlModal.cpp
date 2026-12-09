///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlModal.cpp
/// Description  :  Contains the functionality for a modal dialog/window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlModal.h"

#include "imgui/imgui.h"

namespace Raidcore::UI
{
	void IModal::Render(ImVec2 aCenter)
	{
		if (this->ShouldOpenNextFrame)
		{
			ImGui::OpenPopup(this->GetName().c_str());
			this->OnOpening();
			this->ShouldOpenNextFrame = false;
			this->SetResult(EModalResult::None); /* Reset last result. */
		}

		constexpr ImGuiWindowFlags ModalFlags
			= ImGuiWindowFlags_AlwaysAutoResize
			| ImGuiWindowFlags_NoResize
			| ImGuiWindowFlags_NoCollapse
			| ImGuiWindowFlags_NoMove
			| ImGuiWindowFlags_NoSavedSettings;

		ImGui::SetNextWindowPos(aCenter, ImGuiCond_Always, ImVec2(0.5f, 0.5f));

		float minWidthTitle = (ImGui::GetStyle().WindowPadding.x * 2) + ImGui::CalcTextSize(this->GetDisplayName().c_str()).x;

		/* Ensure the modal title fits. As the window itself auto resizes, but that does not respect the title length. */
		ImGui::SetNextWindowSizeConstraints(ImVec2(minWidthTitle, 0.f), ImVec2(FLT_MAX, FLT_MAX));

		if (!ImGui::BeginPopupModal(this->GetName().c_str(), NULL, ModalFlags))
		{
			return;
		}

		this->RenderContent();

		/* Notify callback. */
		if (this->GetResult() != EModalResult::None)
		{
			this->OnClosing();
		}

		/* If there is still a result. Modal can be closed. */
		/* If the result is EModalResult::None again, the modal failed or similar and should NOT be closed. */
		if (this->GetResult() != EModalResult::None)
		{
			ImGui::CloseCurrentPopup();
			ImGui::EndPopup();

			/* Moved out first, the handler may open the modal again. */
			ModalResultHandler onResult = std::move(this->OnResult);
			this->OnResult = {};

			if (onResult)
			{
				onResult(this->GetResult());
			}

			return;
		}

		ImGui::EndPopup();
	}

	std::string IModal::GetName() const
	{
		assert(!this->GetID().empty());
		assert(!this->DisplayName.IsEmpty());

		return this->GetDisplayName() + "##" + this->ID;
	}

	const std::string& IModal::GetID() const
	{
		return this->ID;
	}

	std::string IModal::GetDisplayName() const
	{
		return this->DisplayName.Text() + this->DisplayNameSuffix;
	}

	EModalResult IModal::GetResult() const
	{
		return this->Result;
	}

	void IModal::OpenModal(ModalResultHandler aOnResult)
	{
		this->OnResult            = std::move(aOnResult);
		this->ShouldOpenNextFrame = true;
	}

	void IModal::SetID(std::string aID)
	{
		this->ID = aID;
	}

	void IModal::SetDisplayName(UI::CText aDisplayName, std::string aSuffix)
	{
		this->DisplayName       = aDisplayName;
		this->DisplayNameSuffix = std::move(aSuffix);
	}

	void IModal::SetResult(EModalResult aResult)
	{
		this->Result = aResult;
	}
}
