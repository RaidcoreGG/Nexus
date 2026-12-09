///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptGeneral.cpp
/// Description  :  General page of the options: language and UI behaviour.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "OptGeneral.h"

#include "imgui/imgui.h"

#include "Engine/Inputs/InputBinds/IbEnum.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Services/EscapeClosing/EscapeClosing.h"
#include "UI/Services/Scaling/Scaling.h"
#include "UI/Backend/Input.h"
#include "UI/Components/MainWindow/MainWindow.h"
#include "Host/GW2/Updater/Updater.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	COptGeneralPage::COptGeneralPage(
		GW2::CUpdater*       aSelfUpdater,
		UI::CLocalization*  aLanguage,
		UI::CScaling*       aScaling,
		UI::CUiInput*       aInput,
		UI::CEscapeClosing* aEscapeClosing,
		UI::CMainWindow*    aMainWindow
	)
	{
		this->SelfUpdater   = aSelfUpdater;
		this->Language      = aLanguage;
		this->Scaling       = aScaling;
		this->Input         = aInput;
		this->EscapeClosing = aEscapeClosing;
		this->MainWindow    = aMainWindow;
	}

	void COptGeneralPage::Render()
	{
		this->RenderLanguage();

		SectionHeader(Lang::Options::UiUx.Text());

		bool dpiScaling = this->Scaling->DpiScaling.Get();
		if (SettingToggle(Lang::Options::DpiScaling.Text(), nullptr, &dpiScaling))
		{
			this->Scaling->DpiScaling.Set(dpiScaling);
		}

		bool clickingRequiresMods = this->Input->FilterClicks.Get();
		if (SettingToggle(Lang::Options::ClickingRequiresModifiers.Text(), nullptr, &clickingRequiresMods))
		{
			this->Input->FilterClicks.Set(clickingRequiresMods);
		}

		if (clickingRequiresMods)
		{
			this->RenderModifiers();
		}

		bool closeOnEscape = this->EscapeClosing->Enabled.Get();
		if (SettingToggle(Lang::Options::CloseOnEscape.Text(), nullptr, &closeOnEscape))
		{
			this->EscapeClosing->Enabled.Set(closeOnEscape);
		}

		bool showAddonsWindowOnGameUpdate = this->MainWindow->ShowAddonsAfterGameUpdate.Get();
		if (SettingToggle(Lang::Options::ShowAddonsAfterGameUpdate.Text(), nullptr, &showAddonsWindowOnGameUpdate))
		{
			this->MainWindow->ShowAddonsAfterGameUpdate.Set(showAddonsWindowOnGameUpdate);
		}

		bool disableFestiveFlair = this->MainWindow->DisableFestiveFlair.Get();
		if (SettingToggle(Lang::Options::DisableFestiveFlair.Text(), nullptr, &disableFestiveFlair))
		{
			this->MainWindow->DisableFestiveFlair.Set(disableFestiveFlair);
		}

		SectionHeader(Lang::Options::Updates.Text());

		bool allowPrereleases = this->SelfUpdater->AllowPrereleases.Get();
		if (SettingToggle(Lang::Options::NexusPrereleases.Text(), Lang::Options::NexusPrereleasesHint.Text(), &allowPrereleases))
		{
			this->SelfUpdater->AllowPrereleases.Set(allowPrereleases);
		}
	}

	void COptGeneralPage::RenderLanguage()
	{
		SectionHeader(Lang::Options::Language.Text());

		std::string activeLang = this->Language->GetActiveLanguage();

		BeginSetting(Lang::Options::Language.Text());
		if (ImGui::BeginCombo("##LanguageSelector", activeLang.c_str()))
		{
			for (const std::string& lang : this->Language->GetLanguages())
			{
				if (ImGui::Selectable(lang.c_str(), lang == activeLang) && lang != activeLang)
				{
					this->Language->SetLanguage(lang);
					this->Language->Language.Set(lang);
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();
	}

	void COptGeneralPage::RenderModifiers()
	{
		struct Modifier_t
		{
			Engine::Input::EModifiers Flag;
			const char*               Label;
		};

		const Modifier_t modifiers[] = {
			{ Engine::Input::EModifiers::Alt,   Lang::Options::ModifierAlt.Text()   },
			{ Engine::Input::EModifiers::Ctrl,  Lang::Options::ModifierCtrl.Text()  },
			{ Engine::Input::EModifiers::Shift, Lang::Options::ModifierShift.Text() }
		};

		ImGuiStyle& style = ImGui::GetStyle();

		float width = 0.f;
		for (const Modifier_t& modifier : modifiers)
		{
			width += ImGui::GetFrameHeight() + style.ItemInnerSpacing.x + ImGui::CalcTextSize(modifier.Label).x + style.ItemSpacing.x;
		}

		Engine::Input::EModifiers mods = this->Input->RequiredModifiers.Get();

		BeginSetting(Lang::Options::Modifiers.Text(), nullptr, width - style.ItemSpacing.x);
		for (size_t i = 0; i < std::size(modifiers); i++)
		{
			if (i > 0) { ImGui::SameLine(); }

			bool isSet = (mods & modifiers[i].Flag) == modifiers[i].Flag;
			if (ImGui::Checkbox(modifiers[i].Label, &isSet))
			{
				if (isSet) { mods |= modifiers[i].Flag; }
				else       { mods &= ~modifiers[i].Flag; }

				this->Input->RequiredModifiers.Set(mods);
			}
		}
		EndSetting();
	}
}
