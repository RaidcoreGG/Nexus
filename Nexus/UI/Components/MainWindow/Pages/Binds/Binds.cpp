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

#include "Engine/Inputs/InputBinds/IbApi.h"
#include "UI/Components/MainWindow/Pages/Binds/BindsCommon.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	CBindsPage::CBindsPage(
		Engine::Input::CInputBindApi* aInputBindApi,
		UI::CBindsMgr*                 aBinds,
		UI::CLocalization*            aLanguage,
		UI::CBindSetterModal*         aBindSetter
	)
	{
		this->InputBindApi = aInputBindApi;
		this->Binds     = aBinds;
		this->Language  = aLanguage;
		this->BindSetter = aBindSetter;

		this->Title     = Lang::Binds::Keybinds;
		this->IconGlyph = ICON_FA_KEYBOARD;

		this->INotifyHandler<Engine::Input::IInputBindUpdateNotifyHandler>::Attach();
		this->INotifyHandler<UI::ILanguageUpdateNotifyHandler>::Attach();
	}

	CBindsPage::~CBindsPage()
	{
		this->INotifyHandler<UI::ILanguageUpdateNotifyHandler>::Detach();
		this->INotifyHandler<Engine::Input::IInputBindUpdateNotifyHandler>::Detach();
	}

	void CBindsPage::OnInputBindUpdateNotify()
	{
		this->IsStale = true;
	}

	void CBindsPage::OnLanguageUpdateNotify()
	{
		this->IsStale = true;
	}

	void CBindsPage::AddSection(std::unique_ptr<UI::IPagedSection> aSection)
	{
		this->Sections.push_back(std::move(aSection));
		this->IsStale = true;
	}

	void CBindsPage::Render()
	{
		if (this->IsStale.exchange(false))
		{
			this->IBCategories = this->Binds->GetInputBinds();

			for (const std::unique_ptr<UI::IPagedSection>& section : this->Sections)
			{
				section->Refresh();
			}

			this->BuildPages();
		}

		this->Pages.Render();
	}

	void CBindsPage::BuildPages()
	{
		this->Pages.Clear();

		this->Pages.AddHeader(std::string("Nexus"));

		for (size_t i = 0; i < this->IBCategories.size(); i++)
		{
			const std::string& name     = this->IBCategories[i].Name;
			bool               isActive = name != "(null)";

			this->Pages.AddPage(
				isActive ? ICON_FA_KEYBOARD : ICON_FA_BAN,
				isActive ? name : std::string(Lang::Binds::Inactive.Text()),
				[this, i]() { RenderBindsScrollPage([this, i]() { this->RenderInputBinds(this->IBCategories[i]); }); }
			);
		}

		for (const std::unique_ptr<UI::IPagedSection>& section : this->Sections)
		{
			section->AddPages(this->Pages);
		}
	}

	void CBindsPage::DeleteStaleBind(const std::string& aIdentifier)
	{
		if (aIdentifier.empty()) { return; }

		this->InputBindApi->Delete(aIdentifier);
	}
}
