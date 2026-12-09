///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptStyleSession.cpp
/// Description  :  State shared by the style pages of the options and their save/revert bar.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "OptStyleSession.h"

#include <windows.h>
#include <shellapi.h>

#include "imgui/imgui.h"

#include "Core/Basics/Base64.h"
#include "UI/Services/Localization/LoclText.h"
#include "UI/Components/Modals/ExportStyleModal.h"
#include "UI/Components/Modals/ImportStyleModal.h"
#include "UI/Services/Style/StyleMgr.h"
#include "Host/GW2/Index/Index.h"

namespace Raidcore::UI
{
	static void RenderStyleActions(StyleSession_t& aSession)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		ImGui::Separator();

		if (ImGui::Button(Lang::Common::Save.Text()))
		{
			aSession.Style->UserStyle.Set(Core::Base64::Encode((unsigned char*)&style, sizeof(ImGuiStyle)));
			aSession.HasUnsaved = false;
		}

		ImGui::SameLine();

		if (ImGui::Button(Lang::Common::Revert.Text()))
		{
			aSession.Style->ApplyStyle();
			aSession.HasUnsaved = false;
		}

		ImGui::SameLine();

		if (ImGui::Button(Lang::Options::StyleSavePreset.Text()))
		{
			aSession.ExportStyle->Open(Core::Base64::Encode((unsigned char*)&style, sizeof(ImGuiStyle)));
		}

		ImGui::SameLine();

		if (ImGui::Button(Lang::Options::StyleImportPreset.Text()))
		{
			aSession.ImportStyle->Open([&aSession](UI::EModalResult aResult)
			{
				if (aResult == UI::EModalResult::OK) { aSession.HasUnsaved = true; }
			});
		}

		ImGui::SameLine();

		if (ImGui::Button(Lang::Options::StyleOpenPresetsFolder.Text()))
		{
			std::string pathStyles = GW2::Index(GW2::EPath::DIR_STYLES).string();
			ShellExecuteA(NULL, "explore", pathStyles.c_str(), NULL, NULL, SW_SHOW);
		}

		if (aSession.HasUnsaved)
		{
			ImGui::SameLine();
			ImGui::AlignTextToFramePadding();
			ImGui::TextDisabled("%s", Lang::Options::StyleEditor::Unsaved.Text());
		}
	}

	void RenderStylePage(StyleSession_t& aSession, const std::function<void()>& aContent)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		/* Separator line and one row of buttons. */
		float actionsHeight = ImGui::GetFrameHeightWithSpacing() + style.ItemSpacing.y + 1.f;

		if (ImGui::BeginChild("Content", ImVec2(0.f, -actionsHeight), false, ImGuiWindowFlags_NoBackground))
		{
			aContent();
		}
		ImGui::EndChild();

		RenderStyleActions(aSession);
	}
}
