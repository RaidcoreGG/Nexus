///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameBinds.h
/// Description  :  Guild Wars 2 binds section of the binds page: game binds and their import.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>
#include <vector>

#include "Engine/Inputs/InputBinds/IbBind.h"
#include "Host/GW2/Inputs/GameBinds/GbEnum.h"
#include "UI/Controls/CtlPagedSection.h"

namespace Raidcore::GW2
{
	class CGameBindsApi;
}

namespace Raidcore::UI
{
	class CBindSetterModal;
	class CLocalization;

	struct GameInputBindPacked_t
	{
		std::string           Name     {};
		std::string           KeysText {};
		Engine::Input::Bind_t Bind     {};

		std::string           KeysText2{};
		Engine::Input::Bind_t Bind2    {};
	};

	struct GameInputBindCategory_t
	{
		std::string                                                Name          {};
		std::unordered_map<GW2::EGameBinds, GameInputBindPacked_t> GameInputBinds{};
	};

	///----------------------------------------------------------------------------------------------------
	/// CGameBindsSection Class
	///----------------------------------------------------------------------------------------------------
	class CGameBindsSection : public UI::IPagedSection
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	aImportDirectory holds the game's own bind exports.
		///----------------------------------------------------------------------------------------------------
		CGameBindsSection(GW2::CGameBindsApi* aGameBindsApi, UI::CLocalization* aLanguage, UI::CBindSetterModal* aBindSetter, const std::filesystem::path& aImportDirectory);

		///----------------------------------------------------------------------------------------------------
		/// Refresh:
		/// 	Copies the game binds for display.
		///----------------------------------------------------------------------------------------------------
		void Refresh() override;

		///----------------------------------------------------------------------------------------------------
		/// AddPages:
		/// 	Adds the import page and one page per game bind category.
		///----------------------------------------------------------------------------------------------------
		void AddPages(CPagedView& aPages) override;

		private:
		GW2::CGameBindsApi*                  GameBindsApi = nullptr;
		UI::CLocalization*                   Language     = nullptr;
		UI::CBindSetterModal*                BindSetter   = nullptr;
		std::filesystem::path                ImportDirectory;

		std::vector<GameInputBindCategory_t> Categories;

		void RenderGameBinds(GameInputBindCategory_t& aCategory);
		void RenderImport();
	};
}
