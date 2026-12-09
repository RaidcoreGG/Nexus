///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BindsPages.cpp
/// Description  :  Pages of the binds window: bind rows of a category.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Binds.h"

#include <algorithm>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "UI/Components/MainWindow/Pages/Binds/BindsCommon.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Components/Modals/BindSetterModal.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlToggle.h"

namespace Raidcore::UI
{
	void CBindsPage::RenderInputBinds(UI::InputBindCategory_t& aCategory)
	{
		UI::CLocalization* langApi = this->Language;

		/* FIXME: This accesses the DownAsync union field. */
		auto isStale = [](const UI::InputBindPacked_t& aBind) { return aBind.Bind.Handler_DownOnlyAsync == nullptr; };

		bool hasStale = std::any_of(aCategory.InputBinds.begin(), aCategory.InputBinds.end(), [&](const auto& aEntry) { return isStale(aEntry.second); });

		CSettingColumns columns = hasStale
			? CSettingColumns({ { Lang::Binds::Keybinds.Text(), GetKeyWidth() }, { nullptr, ImGui::GetFrameHeight() } })
			: CSettingColumns({ { Lang::Binds::Keybinds.Text(), GetKeyWidth() } });

		ImGui::Spacing();
		columns.RenderTitles();

		auto sorted = SortByName<std::string, UI::InputBindPacked_t>(aCategory.InputBinds, [langApi](const std::string& aIdentifier)
		{
			return std::string(langApi->Translate(aIdentifier.c_str()));
		});

		for (auto& [name, entry] : sorted)
		{
			const std::string&     identifier = entry->first;
			UI::InputBindPacked_t& inputBind  = entry->second;
			bool                   stale      = isStale(inputBind);

			ImGui::PushID(identifier.c_str());
			columns.BeginRow(name.c_str(), stale ? Lang::Binds::NotInUse.Text() : nullptr);

			columns.Column(0);
			if (KeyButton(inputBind.KeysText))
			{
				this->BindSetter->Open(identifier);
			}

			if (stale)
			{
				columns.Column(1);
				if (GlyphButton(ICON_FA_TRASH))
				{
					this->DeleteStaleBind(identifier);
				}
			}

			columns.EndRow();
			ImGui::PopID();
		}
	}
}
