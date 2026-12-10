///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  GameBinds.cpp
/// Description  :  Guild Wars 2 binds section of the binds page: game binds and their import.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "GameBinds.h"

#include <algorithm>
#include <filesystem>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "Core/Platform/Common/Path.h"
#include "Core/Platform/Common/Time.h"
#include "Host/GW2/Inputs/GameBinds/GbApi.h"
#include "Host/GW2/Inputs/GameBinds/GbConst.h"
#include "UI/Components/MainWindow/Pages/Binds/BindsCommon.h"
#include "UI/Components/Modals/BindSetterModal.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Services/Binds/BindText.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	CGameBindsSection::CGameBindsSection(GW2::CGameBindsApi* aGameBindsApi, UI::CLocalization* aLanguage, UI::CBindSetterModal* aBindSetter, const std::filesystem::path& aImportDirectory)
	{
		this->GameBindsApi    = aGameBindsApi;
		this->Language        = aLanguage;
		this->BindSetter      = aBindSetter;
		this->ImportDirectory = aImportDirectory;
	}

	void CGameBindsSection::Refresh()
	{
		this->Categories.clear();

		for (auto& [identifier, inputBind] : this->GameBindsApi->GetRegistry())
		{
			std::string catName = GW2::CategoryNameFrom(identifier);

			auto it = std::find_if(this->Categories.begin(), this->Categories.end(), [&catName](const GameInputBindCategory_t& aCategory) { return aCategory.Name == catName; });

			if (it == this->Categories.end())
			{
				this->Categories.push_back(GameInputBindCategory_t{ catName });
				it = this->Categories.end() - 1;
			}

			it->GameInputBinds[identifier] =
			{
				GW2::NameFrom(identifier),
				IBToString(inputBind.Primary, true),
				inputBind.Primary,
				IBToString(inputBind.Secondary, true),
				inputBind.Secondary
			};
		}
	}

	void CGameBindsSection::AddPages(CPagedView& aPages)
	{
		aPages.AddHeader(std::string("Guild Wars 2"));
		aPages.AddPage(ICON_FA_FILE_IMPORT, Lang::Binds::Import, [this]() { RenderBindsScrollPage([this]() { this->RenderImport(); }); });

		for (size_t i = 0; i < this->Categories.size(); i++)
		{
			aPages.AddPage(
				ICON_FA_GAMEPAD,
				std::string(this->Language->Translate(this->Categories[i].Name.c_str())),
				[this, i]() { RenderBindsScrollPage([this, i]() { this->RenderGameBinds(this->Categories[i]); }); }
			);
		}
	}

	void CGameBindsSection::RenderGameBinds(GameInputBindCategory_t& aCategory)
	{
		UI::CLocalization*  langApi = this->Language;
		GW2::CGameBindsApi* gbapi   = this->GameBindsApi;

		CSettingColumns columns({ { Lang::Binds::Primary.Text(), GetKeyWidth() }, { Lang::Binds::Secondary.Text(), GetKeyWidth() } });

		ImGui::Spacing();
		columns.RenderTitles();

		auto sorted = SortByName<GW2::EGameBinds, GameInputBindPacked_t>(aCategory.GameInputBinds, [langApi](const GW2::EGameBinds& aIdentifier)
		{
			return std::string(langApi->Translate(GW2::NameFrom(aIdentifier).c_str()));
		});

		for (auto& [name, entry] : sorted)
		{
			GW2::EGameBinds        identifier = entry->first;
			GameInputBindPacked_t& inputBind  = entry->second;

			ImGui::PushID(static_cast<int>(identifier));
			columns.BeginRow(name.c_str());

			columns.Column(0);
			ImGui::PushID("Primary");
			if (KeyButton(inputBind.KeysText))
			{
				this->BindSetter->Open(name, inputBind.Bind, [gbapi, identifier](const Engine::Input::Bind_t& aBind) { gbapi->Set(identifier, aBind, true, false); });
			}
			ImGui::PopID();

			columns.Column(1);
			ImGui::PushID("Secondary");
			if (KeyButton(inputBind.KeysText2))
			{
				this->BindSetter->Open(name, inputBind.Bind2, [gbapi, identifier](const Engine::Input::Bind_t& aBind) { gbapi->Set(identifier, aBind, false, false); });
			}
			ImGui::PopID();

			columns.EndRow();
			ImGui::PopID();
		}
	}

	void CGameBindsSection::RenderImport()
	{
		static long long                          s_LastChecked = 0;
		static std::vector<std::filesystem::path> s_BindConfigs;

		ImGui::Spacing();
		ImGui::TextWrapped("%s", Lang::Binds::GameBindsUsage.Text());
		ImGui::TextWrapped("%s", Lang::Binds::GameBindsMatch.Text());
		ImGui::Spacing();
		ImGui::Separator();

		BeginSetting(Lang::Binds::Import.Text());
		if (ImGui::BeginCombo("##ImportGameBinds", Lang::Common::Select.Text()))
		{
			long long now = Core::Time::GetTimestamp();

			if (now - s_LastChecked > 10)
			{
				const std::filesystem::path& dir = this->ImportDirectory;

				if (!std::filesystem::exists(dir))
				{
					std::filesystem::create_directories(dir);
				}

				s_BindConfigs.clear();

				for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(dir))
				{
					const std::filesystem::path& path = entry.path();

					if (std::filesystem::is_directory(path)) { continue; }
					if (std::filesystem::file_size(path) == 0) { continue; }
					if (Core::HasExtension(path, L".xml"))
					{
						s_BindConfigs.push_back(path);
					}
				}

				s_LastChecked = now;
			}

			for (const std::filesystem::path& path : s_BindConfigs)
			{
				if (ImGui::Selectable(path.filename().string().c_str()))
				{
					this->GameBindsApi->Load(path);
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();
	}
}
