///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  QaPreview.cpp
/// Description  :  Preview of the Quick Access bar for its options.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "QuickAccess.h"

#include <algorithm>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	struct PreviewEntry_t
	{
		std::string                  ID;
		Engine::Graphics::Texture_t* Icon;
		bool                         IsHidden;
	};

	/* The shortcuts at a readable size. Returns the one that was clicked, empty if none. */
	static std::string RenderBar(const std::vector<PreviewEntry_t>& aEntries, bool aIsVertical)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float size    = ImGui::GetFrameHeight() * 1.5f;
		float pad     = size * 0.1f;
		float spacing = style.ItemInnerSpacing.x;
		float lineEnd = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x;

		ImDrawList* drawList = ImGui::GetWindowDrawList();

		std::string clicked;

		for (size_t i = 0; i < aEntries.size(); i++)
		{
			const PreviewEntry_t& entry = aEntries[i];

			if (i > 0 && !aIsVertical)
			{
				ImGui::SameLine(0.f, spacing);

				if (ImGui::GetCursorPosX() + size > lineEnd)
				{
					ImGui::NewLine();
				}
			}

			ImGui::PushID(entry.ID.c_str());

			ImVec2 min = ImGui::GetCursorScreenPos();
			ImVec2 max = ImVec2(min.x + size, min.y + size);

			if (ImGui::InvisibleButton("##Shortcut", ImVec2(size, size)))
			{
				clicked = entry.ID;
			}

			bool isHovered = ImGui::IsItemHovered();

			SelectionFrame(min, max, false, isHovered);

			ImU32 tint = ImGui::GetColorU32(ImVec4(1.f, 1.f, 1.f, entry.IsHidden ? 0.25f : 1.f));

			if (entry.Icon)
			{
				drawList->AddImage(entry.Icon->Resource, ImVec2(min.x + pad, min.y + pad), ImVec2(max.x - pad, max.y - pad), ImVec2(0, 0), ImVec2(1, 1), tint);
			}
			else
			{
				drawList->AddRect(ImVec2(min.x + pad, min.y + pad), ImVec2(max.x - pad, max.y - pad), ImGui::GetColorU32(ImGuiCol_TextDisabled), style.GrabRounding);
			}

			if (entry.IsHidden)
			{
				drawList->AddText(ImVec2(min.x + pad, max.y - pad - ImGui::GetTextLineHeight()), ImGui::GetColorU32(ImGuiCol_Text), ICON_FA_EYE_SLASH);
			}

			if (isHovered)
			{
				ImGui::SetTooltip("%s", entry.ID.c_str());
			}

			ImGui::PopID();
		}

		return clicked;
	}

	void CQuickAccess::RenderPreview()
	{
		std::vector<std::string> suppressed = this->SuppressedShortcuts.Get();
		std::vector<PreviewEntry_t> entries;

		{
			const std::lock_guard<std::mutex> lock(this->Mutex);

			for (auto& [id, shortcut] : this->Registry)
			{
				if (!shortcut->IsActive()) { continue; }

				bool isHidden = std::find(suppressed.begin(), suppressed.end(), id) != suppressed.end();
				entries.push_back(PreviewEntry_t{ id, shortcut->GetIcon(), isHidden });
			}
		}

		if (entries.empty())
		{
			ImGui::TextDisabled("%s", Lang::Common::NothingHere.Text());
			return;
		}

		std::string toggled = RenderBar(entries, this->VerticalLayout.Get());

		ImGui::TextDisabled("%s", Lang::Options::QaPreviewHint.Text());

		if (toggled.empty()) { return; }

		auto it = std::find(suppressed.begin(), suppressed.end(), toggled);

		if (it != suppressed.end()) { suppressed.erase(it); }
		else                        { suppressed.push_back(toggled); }

		this->SuppressedShortcuts.Set(suppressed);
	}
}
