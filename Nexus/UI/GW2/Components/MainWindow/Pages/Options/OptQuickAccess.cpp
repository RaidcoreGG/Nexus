///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptQuickAccess.cpp
/// Description  :  Quick Access page of the options: placement, visibility and hidden shortcuts.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "OptQuickAccess.h"

#include <algorithm>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "Engine/Graphics/Renderer/RdrContext.h"
#include "UI/GW2/Components/HUD/QuickAccess/QuickAccess.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Controls/CtlGlyphButton.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/GW2/Components/HUD/QuickAccess/QaConst.h"

namespace Raidcore::UI
{
	COptQuickAccessPage::COptQuickAccessPage(Engine::Graphics::RenderContext_t* aRenderContext, UI::CQuickAccess* aQuickAccess)
	{
		this->RenderContext = aRenderContext;
		this->QuickAccess   = aQuickAccess;
	}

	void COptQuickAccessPage::Render()
	{
		CQuickAccess* qactx = this->QuickAccess;

		SectionHeader(Lang::Options::QaPreview.Text());
		qactx->RenderPreview();
		this->RenderHiddenShortcuts();

		this->RenderPlacement();

		SectionHeader(Lang::Options::UiUx.Text());

		bool verticalLayout = qactx->VerticalLayout.Get();
		if (SettingToggle(Lang::Options::QaVerticalLayout.Text(), nullptr, &verticalLayout))
		{
			qactx->VerticalLayout.Set(verticalLayout);
		}

		bool onlyShowOnHover = qactx->OnlyShowOnHover.Get();
		if (SettingToggle(Lang::Options::QaHideUnlessHovered.Text(), nullptr, &onlyShowOnHover))
		{
			qactx->OnlyShowOnHover.Set(onlyShowOnHover);
		}

		bool notifyChangelog = qactx->NotifyChangelog.Get();
		if (SettingToggle(Lang::Options::QaNotifyChangelog.Text(), nullptr, &notifyChangelog))
		{
			qactx->NotifyChangelog.Set(notifyChangelog);
		}
	}

	void COptQuickAccessPage::RenderPlacement()
	{
		CQuickAccess* qactx = this->QuickAccess;

		SectionHeader(Lang::Options::QuickAccess.Text());

		struct VisibilityOption_t
		{
			EQaVisibility Value;
			CText         Label;
		};

		static const VisibilityOption_t s_Visibilities[] = {
			{ EQaVisibility::AlwaysShow,  Lang::QuickAccess::AlwaysShow     },
			{ EQaVisibility::Gameplay,    Lang::QuickAccess::DuringGameplay },
			{ EQaVisibility::OutOfCombat, Lang::QuickAccess::OutOfCombat    },
			{ EQaVisibility::InCombat,    Lang::QuickAccess::InCombat       },
			{ EQaVisibility::Hide,        Lang::QuickAccess::NeverShow      }
		};

		EQaVisibility visibility = qactx->Visibility.Get();
		BeginSetting(Lang::Options::QaVisibility.Text());
		if (ImGui::BeginCombo("##QAVisibilitySelector", EQaVisibilityToText(visibility).Text()))
		{
			for (const VisibilityOption_t& option : s_Visibilities)
			{
				if (ImGui::Selectable(option.Label.Text(), visibility == option.Value))
				{
					qactx->Visibility.Set(option.Value);
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();

		struct PositionOption_t
		{
			EQaPosition Value;
			CText       Label;
		};

		static const PositionOption_t s_Positions[] = {
			{ EQaPosition::Extend, Lang::QuickAccess::PosExtend },
			{ EQaPosition::Under,  Lang::QuickAccess::PosUnder  },
			{ EQaPosition::Bottom, Lang::QuickAccess::PosBottom },
			{ EQaPosition::Custom, Lang::QuickAccess::PosCustom }
		};

		EQaPosition position = qactx->Location.Get();
		BeginSetting(Lang::Options::QaLocation.Text());
		if (ImGui::BeginCombo("##QALocationSelector", EQaPositionToText(position).Text()))
		{
			for (const PositionOption_t& option : s_Positions)
			{
				if (ImGui::Selectable(option.Label.Text(), position == option.Value))
				{
					qactx->Location.Set(option.Value);
				}
			}
			ImGui::EndCombo();
		}
		EndSetting();

		float limit = static_cast<float>(this->RenderContext->Window.Height);

		ImVec2 offset{ qactx->OffsetX.Get(), qactx->OffsetY.Get() };
		BeginSetting(Lang::Options::QaOffset.Text());
		if (ImGui::DragFloat2("##QAOffsetInput", (float*)&offset, 1.0f, -limit, limit))
		{
			qactx->OffsetX.Set(offset.x);
			qactx->OffsetY.Set(offset.y);
		}
		EndSetting();
	}

	void COptQuickAccessPage::RenderHiddenShortcuts()
	{
		CQuickAccess* qactx = this->QuickAccess;

		ImGui::Spacing();

		std::vector<std::string> suppressedIcons = qactx->SuppressedShortcuts.Get();

		ImGui::SetNextItemWidth(-FLT_MIN);
		if (ImGui::BeginCombo("##QASuppressSelector", Lang::Options::QaSelectIconToHide.Text()))
		{
			for (const std::string& id : qactx->GetShortcutIdentifiers())
			{
				if (ImGui::Selectable(id.c_str()) && std::find(suppressedIcons.begin(), suppressedIcons.end(), id) == suppressedIcons.end())
				{
					suppressedIcons.push_back(id);
					qactx->SuppressedShortcuts.Set(suppressedIcons);
				}
			}
			ImGui::EndCombo();
		}

		ImGui::Spacing();

		std::string removeSuppress{};

		for (const std::string& id : suppressedIcons)
		{
			BeginSetting(id.c_str(), nullptr, ImGui::GetFrameHeight());
			if (GlyphButton(ICON_FA_EYE, Lang::Common::Show.Text()))
			{
				removeSuppress = id;
			}
			EndSetting();
		}

		if (!removeSuppress.empty())
		{
			auto it = std::find(suppressedIcons.begin(), suppressedIcons.end(), removeSuppress);
			if (it != suppressedIcons.end())
			{
				suppressedIcons.erase(it);
				qactx->SuppressedShortcuts.Set(suppressedIcons);
			}
		}
	}
}
