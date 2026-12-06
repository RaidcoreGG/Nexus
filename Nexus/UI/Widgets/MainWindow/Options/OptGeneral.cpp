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
#include "Host/GW2/Context.h"
#include "Host/GW2/Updater/Updater.h"
#include "UI/Controls/CtlSetting.h"

namespace Raidcore::UI
{
	void COptGeneralPage::Render()
	{
		static GW2::CContext*      ctx           = GW2::CContext::GetContext();
		static UI::CUiContext*     uictx         = ctx->GetUIContext();
		static UI::CScaling*       scaling       = uictx->GetScaling();
		static UI::CUiInput*       uiInput       = uictx->GetInput();
		static UI::CEscapeClosing* escapeClosing = uictx->GetEscapeClosingService();
		static CMainWindow*        mainWindow    = uictx->GetMainWindow();
		static CQuickAccess*       qactx         = uictx->GetQuickAccess();
		static GW2::CMouseResetFix* mouseResetFix = ctx->GetMouseResetFix();
		static GW2::CUpdater*       selfUpdater   = ctx->GetSelfUpdater();

		this->RenderLanguage();

		SectionHeader(Lang::Options::UiUx.Text());

		bool dpiScaling = scaling->DpiScaling.Get();
		if (SettingToggle(Lang::Options::DpiScaling.Text(), nullptr, &dpiScaling))
		{
			scaling->DpiScaling.Set(dpiScaling);
		}

		bool clickingRequiresMods = uiInput->FilterClicks.Get();
		if (SettingToggle(Lang::Options::ClickingRequiresModifiers.Text(), nullptr, &clickingRequiresMods))
		{
			uiInput->FilterClicks.Set(clickingRequiresMods);
			uictx->Invalidate();
		}

		if (clickingRequiresMods)
		{
			this->RenderModifiers();
		}

		bool lockHiddenCursor = mouseResetFix->LockCursor.Get();
		if (SettingToggle(Lang::Options::LockCursor.Text(), nullptr, &lockHiddenCursor))
		{
			mouseResetFix->LockCursor.Set(lockHiddenCursor);
		}

		bool resetHiddenCursor = mouseResetFix->ResetCursor.Get();
		if (SettingToggle(Lang::Options::ResetCursor.Text(), nullptr, &resetHiddenCursor))
		{
			mouseResetFix->ResetCursor.Set(resetHiddenCursor);
		}

		bool closeOnEscape = escapeClosing->Enabled.Get();
		if (SettingToggle(Lang::Options::CloseOnEscape.Text(), nullptr, &closeOnEscape))
		{
			escapeClosing->Enabled.Set(closeOnEscape);
		}

		bool showAddonsWindowOnGameUpdate = mainWindow->ShowAddonsAfterGameUpdate.Get();
		if (SettingToggle(Lang::Options::ShowAddonsAfterGameUpdate.Text(), nullptr, &showAddonsWindowOnGameUpdate))
		{
			mainWindow->ShowAddonsAfterGameUpdate.Set(showAddonsWindowOnGameUpdate);
		}

		bool disableFestiveFlair = qactx->DisableFestiveFlair.Get();
		if (SettingToggle(Lang::Options::DisableFestiveFlair.Text(), nullptr, &disableFestiveFlair))
		{
			qactx->DisableFestiveFlair.Set(disableFestiveFlair);
		}

		SectionHeader(Lang::Options::Updates.Text());

		bool allowPrereleases = selfUpdater->AllowPrereleases.Get();
		if (SettingToggle(Lang::Options::NexusPrereleases.Text(), Lang::Options::NexusPrereleasesHint.Text(), &allowPrereleases))
		{
			selfUpdater->AllowPrereleases.Set(allowPrereleases);
		}
	}

	void COptGeneralPage::RenderLanguage()
	{
		static UI::CLocalization* langApi = GW2::CContext::GetContext()->GetUIContext()->GetLocalization();

		SectionHeader(Lang::Options::Language.Text());

		std::string activeLang = langApi->GetActiveLanguage();

		BeginSetting(Lang::Options::Language.Text());
		if (ImGui::BeginCombo("##LanguageSelector", activeLang.c_str()))
		{
			for (const std::string& lang : langApi->GetLanguages())
			{
				if (ImGui::Selectable(lang.c_str(), lang == activeLang) && lang != activeLang)
				{
					langApi->SetLanguage(lang);
					langApi->Language.Set(lang);
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();
	}

	void COptGeneralPage::RenderModifiers()
	{
		static UI::CUiContext* uictx   = GW2::CContext::GetContext()->GetUIContext();
		static UI::CUiInput*   uiInput = uictx->GetInput();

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

		Engine::Input::EModifiers mods = uiInput->RequiredModifiers.Get();

		BeginSetting(Lang::Options::Modifiers.Text(), nullptr, width - style.ItemSpacing.x);
		for (size_t i = 0; i < std::size(modifiers); i++)
		{
			if (i > 0) { ImGui::SameLine(); }

			bool isSet = (mods & modifiers[i].Flag) == modifiers[i].Flag;
			if (ImGui::Checkbox(modifiers[i].Label, &isSet))
			{
				if (isSet) { mods |= modifiers[i].Flag; }
				else       { mods &= ~modifiers[i].Flag; }

				uiInput->RequiredModifiers.Set(mods);
				uictx->Invalidate();
			}
		}
		EndSetting();
	}
}
