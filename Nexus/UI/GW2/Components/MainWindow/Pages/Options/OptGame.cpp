///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptGame.cpp
/// Description  :  Guild Wars 2 section of the options: the hidden cursor fixes and QuickAccess.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "OptGame.h"

#include <functional>
#include <string>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "Host/GW2/Inputs/MouseResetFix.h"
#include "UI/Controls/CtlSetting.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	static void RenderScrollPage(const std::function<void()>& aContent)
	{
		if (ImGui::BeginChild("Content", ImVec2(0.f, 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			aContent();
		}
		ImGui::EndChild();
	}

	COptGameSection::COptGameSection(
		Engine::Graphics::RenderContext_t* aRenderContext,
		GW2::CMouseResetFix*               aMouseResetFix,
		UI::CQuickAccess*                  aQuickAccess
	)
		: MouseResetFix(aMouseResetFix)
		, QuickAccess(aRenderContext, aQuickAccess)
	{
	}

	void COptGameSection::AddPages(CPagedView& aPages)
	{
		aPages.AddHeader(std::string("Guild Wars 2"));
		aPages.AddPage(ICON_FA_SLIDERS,     Lang::Options::General,     [this]() { RenderScrollPage([this]() { this->Render(); }); });
		aPages.AddPage(ICON_FA_TABLE_CELLS, Lang::Options::QuickAccess, [this]() { RenderScrollPage([this]() { this->QuickAccess.Render(); }); });
	}

	void COptGameSection::Render()
	{
		SectionHeader(Lang::Options::UiUx.Text());

		bool lockHiddenCursor = this->MouseResetFix->LockCursor.Get();
		if (SettingToggle(Lang::Options::LockCursor.Text(), nullptr, &lockHiddenCursor))
		{
			this->MouseResetFix->LockCursor.Set(lockHiddenCursor);
		}

		bool resetHiddenCursor = this->MouseResetFix->ResetCursor.Get();
		if (SettingToggle(Lang::Options::ResetCursor.Text(), nullptr, &resetHiddenCursor))
		{
			this->MouseResetFix->ResetCursor.Set(resetHiddenCursor);
		}
	}
}
