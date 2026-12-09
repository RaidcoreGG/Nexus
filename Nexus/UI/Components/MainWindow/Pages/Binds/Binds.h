///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Binds.h
/// Description  :  Contains the content of the binds window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Engine/Inputs/InputBinds/IbMapping.h"
#include "UI/Controls/CtlPagedSection.h"
#include "UI/Controls/CtlPagedView.h"
#include "UI/Controls/CtlPage.h"
#include "UI/Services/Binds/BindsMgr.h"
#include "UI/Services/Localization/LoclNotify.h"
#include "Engine/Inputs/InputBinds/IbNotify.h"

namespace Raidcore::Engine::Input
{
	class CInputBindApi;
}

namespace Raidcore::UI
{
	class CLocalization;
	class CBindSetterModal;

	class CBindsPage
		: public UI::IPage
		, public Engine::Input::IInputBindUpdateNotifyHandler
		, public UI::ILanguageUpdateNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CBindsPage(
			Engine::Input::CInputBindApi* aInputBindApi,
			UI::CBindsMgr*                 aBinds,
			UI::CLocalization*            aLanguage,
			UI::CBindSetterModal*         aBindSetter
		);
		~CBindsPage();

		void Render() override;

		void OnInputBindUpdateNotify() override;

		void OnLanguageUpdateNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// AddSection:
		/// 	Adds pages after the Nexus and addon binds, e.g. the game binds. Only before the first frame.
		///----------------------------------------------------------------------------------------------------
		void AddSection(std::unique_ptr<UI::IPagedSection> aSection);

		private:
		Engine::Input::CInputBindApi*            InputBindApi = nullptr;
		UI::CBindsMgr*                            Binds     = nullptr;
		UI::CLocalization*                       Language  = nullptr;
		UI::CBindSetterModal*                    BindSetter = nullptr;

		std::vector<UI::InputBindCategory_t>     IBCategories;
		std::vector<std::unique_ptr<UI::IPagedSection>> Sections;

		CPagedView                               Pages;
		std::atomic<bool>                        IsStale{ true };

		///----------------------------------------------------------------------------------------------------
		/// BuildPages:
		/// 	One page per Nexus/addon bind category, then the pages of the sections.
		///----------------------------------------------------------------------------------------------------
		void BuildPages();

		void RenderInputBinds(UI::InputBindCategory_t& aCategory);

		void DeleteStaleBind(const std::string& aIdentifier);
	};
}
