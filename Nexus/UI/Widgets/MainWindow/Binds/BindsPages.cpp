///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BindsPages.cpp
/// Description  :  Pages of the binds window: bind rows of a category and the game bind import.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Binds.h"

#include <algorithm>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "Core/Platform/Common/Path.h"
#include "Core/Platform/Common/Time.h"
#include "Host/GW2/Context.h"
#include "Host/GW2/Index/Index.h"
#include "Host/GW2/Inputs/GameBinds/GbConst.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Controls/CtlToggle.h"

namespace Raidcore::UI
{
	static float GetKeyWidth()
	{
		return ImGui::GetFontSize() * 10.f;
	}

	/* A key combination as a button of the key column, the full text as tooltip when it does not fit. */
	static bool KeyButton(const std::string& aKeys)
	{
		bool isClicked = ImGui::Button(aKeys.c_str(), ImVec2(GetKeyWidth(), 0.f));

		if (ImGui::IsItemHovered() && ImGui::CalcTextSize(aKeys.c_str()).x > GetKeyWidth() - ImGui::GetStyle().FramePadding.x * 2.f)
		{
			ImGui::SetTooltip("%s", aKeys.c_str());
		}

		return isClicked;
	}

	template <typename TKey, typename TBind>
	static std::vector<std::pair<std::string, std::pair<const TKey, TBind>*>> SortByName(std::unordered_map<TKey, TBind>& aBinds, const std::function<std::string(const TKey&)>& aName)
	{
		std::vector<std::pair<std::string, std::pair<const TKey, TBind>*>> sorted;
		sorted.reserve(aBinds.size());

		for (auto& entry : aBinds)
		{
			sorted.emplace_back(aName(entry.first), &entry);
		}

		std::sort(sorted.begin(), sorted.end(), [](const auto& lhs, const auto& rhs) { return lhs.first < rhs.first; });

		return sorted;
	}

	void CBindsWindow::RenderInputBinds(UI::InputBindCategory_t& aCategory)
	{
		static GW2::CContext*                ctx     = GW2::CContext::GetContext();
		static UI::CLocalization*            langApi = ctx->GetUIContext()->GetLocalization();
		static Engine::Input::CInputBindApi* ibapi   = ctx->GetInputBindApi();

		/* FIXME: This accesses the DownAsync union field. */
		auto isStale = [](const UI::InputBindPacked_t& aBind) { return aBind.Bind.Handler_DownOnlyAsync == nullptr; };

		bool hasStale = std::any_of(aCategory.InputBinds.begin(), aCategory.InputBinds.end(), [&](const auto& aEntry) { return isStale(aEntry.second); });

		CSettingColumns columns = hasStale
			? CSettingColumns({ { Lang::Binds::Keybinds.Text(), GetKeyWidth() }, { Lang::Binds::PassThroughColumn.Text(), CalcToggleWidth() }, { nullptr, ImGui::GetFrameHeight() } })
			: CSettingColumns({ { Lang::Binds::Keybinds.Text(), GetKeyWidth() }, { Lang::Binds::PassThroughColumn.Text(), CalcToggleWidth() } });

		ImGui::Spacing();
		columns.RenderTitles();

		auto sorted = SortByName<std::string, UI::InputBindPacked_t>(aCategory.InputBinds, [](const std::string& aIdentifier)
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
				this->BindSetterModal.SetTarget(identifier);
			}

			columns.Column(1);
			if (Toggle("##PassThrough", &inputBind.Bind.Passthrough))
			{
				ibapi->SetPassthrough(identifier, inputBind.Bind.Passthrough);
			}
			if (ImGui::IsItemHovered())
			{
				ImGui::SetTooltip("%s", Lang::Binds::PassThrough.Text());
			}

			if (stale)
			{
				columns.Column(2);
				if (GlyphButton(ICON_FA_TRASH))
				{
					this->DeleteStaleBind(identifier);
				}
			}

			columns.EndRow();
			ImGui::PopID();
		}
	}

	void CBindsWindow::RenderGameBinds(UI::GameInputBindCategory_t& aCategory)
	{
		static UI::CLocalization* langApi = GW2::CContext::GetContext()->GetUIContext()->GetLocalization();

		CSettingColumns columns({ { Lang::Binds::Primary.Text(), GetKeyWidth() }, { Lang::Binds::Secondary.Text(), GetKeyWidth() } });

		ImGui::Spacing();
		columns.RenderTitles();

		auto sorted = SortByName<GW2::EGameBinds, UI::GameInputBindPacked_t>(aCategory.GameInputBinds, [](const GW2::EGameBinds& aIdentifier)
		{
			return std::string(langApi->Translate(GW2::NameFrom(aIdentifier).c_str()));
		});

		for (auto& [name, entry] : sorted)
		{
			GW2::EGameBinds            identifier = entry->first;
			UI::GameInputBindPacked_t& inputBind  = entry->second;

			ImGui::PushID(static_cast<int>(identifier));
			columns.BeginRow(name.c_str());

			columns.Column(0);
			ImGui::PushID("Primary");
			if (KeyButton(inputBind.KeysText))
			{
				this->BindSetterModal.SetTarget(identifier, true);
			}
			ImGui::PopID();

			columns.Column(1);
			ImGui::PushID("Secondary");
			if (KeyButton(inputBind.KeysText2))
			{
				this->BindSetterModal.SetTarget(identifier, false);
			}
			ImGui::PopID();

			columns.EndRow();
			ImGui::PopID();
		}
	}

	void CBindsWindow::RenderGameBindsImport()
	{
		static GW2::CContext* ctx = GW2::CContext::GetContext();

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
				std::filesystem::path dir = GW2::Index(GW2::EPath::DIR_GW2_INPUTBINDS);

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
					ctx->GetGameBindsApi()->Load(path);

					/* Refreshes the displayed binds. */
					ctx->GetUIContext()->Invalidate();
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();
	}
}
