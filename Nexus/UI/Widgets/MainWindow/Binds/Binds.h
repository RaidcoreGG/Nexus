///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Binds.h
/// Description  :  Contains the content of the binds window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <map>
#include <string>
#include <vector>

#include "Host/GW2/Inputs/GameBinds/GbEnum.h"
#include "Engine/Inputs/InputBinds/IbMapping.h"
#include "UI/Controls/CtlPagedView.h"
#include "UI/Controls/CtlSubWindow.h"
#include "UI/UiBinds.h"
#include "BindSetterModal.h"

namespace Raidcore::UI
{
	class CBindsWindow : public UI::ISubWindow
	{
		public:
		CBindsWindow();
		void RenderContent() override;
		void RenderSubWindows() override;

		private:
		CBindSetterModal                         BindSetterModal;

		std::vector<UI::InputBindCategory_t>     IBCategories;
		std::vector<UI::GameInputBindCategory_t> GIBCategories;

		CPagedView                               Pages;

		///----------------------------------------------------------------------------------------------------
		/// BuildPages:
		/// 	One page per Nexus/addon bind category, the game bind import and one page per game category.
		///----------------------------------------------------------------------------------------------------
		void BuildPages();

		void RenderInputBinds(UI::InputBindCategory_t& aCategory);
		void RenderGameBinds(UI::GameInputBindCategory_t& aCategory);
		void RenderGameBindsImport();

		void DeleteStaleBind(const std::string& aIdentifier);
	};
}
