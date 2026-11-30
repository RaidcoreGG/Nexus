///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Binds.cpp
/// Description  :  Contains the content of the binds window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Binds.h"

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "Host/GW2/Context.h"

namespace Raidcore::UI
{
	static void RenderScrollPage(const std::function<void()>& aContent)
	{
		if (ImGui::BeginChild("Content", ImVec2(0.f, 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			aContent();
		}
		ImGui::EndChild();
	}

	CBindsWindow::CBindsWindow()
	{
		this->Name        = "Binds";
		this->DisplayName = Lang::Binds::Keybinds;
		this->IconGlyph   = ICON_FA_KEYBOARD;
		this->IsHost      = true;

		this->Invalidate();
	}

	void CBindsWindow::RenderContent()
	{
		if (this->IsInvalid)
		{
			static UI::CUiContext*     uictx    = GW2::CContext::GetContext()->GetUIContext();
			static UI::CEscapeClosing* escclose = uictx->GetEscapeClosingService();

			escclose->Deregister(this->GetVisibleStatePtr());
			escclose->Register(this->GetNameID().c_str(), this->GetVisibleStatePtr());

			this->IBCategories  = uictx->GetInputBinds();
			this->GIBCategories = uictx->GetGameBinds();
			this->BuildPages();

			this->IsInvalid = false;
		}

		this->Pages.Render();
	}

	void CBindsWindow::RenderSubWindows()
	{
		if (this->BindSetterModal.Render() && this->BindSetterModal.GetResult() != UI::EModalResult::None)
		{
			this->Invalidate();
		}
	}

	void CBindsWindow::BuildPages()
	{
		static UI::CLocalization* langApi = GW2::CContext::GetContext()->GetUIContext()->GetLocalization();

		this->Pages.Clear();

		this->Pages.AddHeader(std::string("Nexus"));

		for (size_t i = 0; i < this->IBCategories.size(); i++)
		{
			const std::string& name     = this->IBCategories[i].Name;
			bool               isActive = name != "(null)";

			this->Pages.AddPage(
				isActive ? ICON_FA_KEYBOARD : ICON_FA_BAN,
				isActive ? name : std::string(Lang::Binds::Inactive.Text()),
				[this, i]() { RenderScrollPage([this, i]() { this->RenderInputBinds(this->IBCategories[i]); }); }
			);
		}

		this->Pages.AddHeader(std::string("Guild Wars 2"));
		this->Pages.AddPage(ICON_FA_FILE_IMPORT, Lang::Binds::Import, [this]() { RenderScrollPage([this]() { this->RenderGameBindsImport(); }); });

		for (size_t i = 0; i < this->GIBCategories.size(); i++)
		{
			this->Pages.AddPage(
				ICON_FA_GAMEPAD,
				std::string(langApi->Translate(this->GIBCategories[i].Name.c_str())),
				[this, i]() { RenderScrollPage([this, i]() { this->RenderGameBinds(this->GIBCategories[i]); }); }
			);
		}
	}

	void CBindsWindow::DeleteStaleBind(const std::string& aIdentifier)
	{
		if (aIdentifier.empty()) { return; }

		static Engine::Input::CInputBindApi* inputBindApi = GW2::CContext::GetContext()->GetInputBindApi();

		inputBindApi->Delete(aIdentifier);
	}
}
