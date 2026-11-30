///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlPagedView.cpp
/// Description  :  Side navigation with the active page shown beside it.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlPagedView.h"

#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include "CtlSideNav.h"

namespace Raidcore::UI
{
	const char* CPagedView::Entry_t::GetLabel() const
	{
		return this->Name.empty() ? this->Label.Text() : this->Name.c_str();
	}

	void CPagedView::AddHeader(CText aLabel)
	{
		this->Add(Entry_t{ nullptr, aLabel, {}, nullptr });
	}

	void CPagedView::AddHeader(std::string aLabel)
	{
		this->Add(Entry_t{ nullptr, {}, std::move(aLabel), nullptr });
	}

	void CPagedView::AddPage(const char* aGlyph, CText aLabel, std::function<void()> aRender)
	{
		this->Add(Entry_t{ aGlyph, aLabel, {}, std::move(aRender) });
	}

	void CPagedView::AddPage(const char* aGlyph, std::string aLabel, std::function<void()> aRender)
	{
		this->Add(Entry_t{ aGlyph, {}, std::move(aLabel), std::move(aRender) });
	}

	void CPagedView::Clear()
	{
		this->ActiveLabel = this->Active < this->Entries.size() ? this->Entries[this->Active].GetLabel() : "";
		this->Entries.clear();
		this->Active = SIZE_MAX;
	}

	void CPagedView::Add(Entry_t aEntry)
	{
		if (aEntry.Render)
		{
			bool isFirstPage = this->Active == SIZE_MAX;
			bool wasActive   = !this->ActiveLabel.empty() && this->ActiveLabel == aEntry.GetLabel();

			if (isFirstPage || wasActive)
			{
				this->Active = this->Entries.size();
			}

			if (wasActive)
			{
				this->ActiveLabel.clear();
			}
		}

		this->Entries.push_back(std::move(aEntry));
	}

	void CPagedView::Render()
	{
		if (ImGui::BeginChild("Nav", ImVec2(ImGui::GetFontSize() * 12.f, 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			for (size_t i = 0; i < this->Entries.size(); i++)
			{
				const Entry_t& entry = this->Entries[i];

				if (!entry.Render)
				{
					SideNavHeader(entry.GetLabel());
					continue;
				}

				ImGui::PushID(static_cast<int>(i));
				if (SideNavItem(entry.Glyph, entry.GetLabel(), i == this->Active))
				{
					this->Active = i;
				}
				ImGui::PopID();
			}
		}
		ImGui::EndChild();

		ImGui::SameLine();
		ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
		ImGui::SameLine();

		if (ImGui::BeginChild("Page", ImVec2(0.f, 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			if (this->Active < this->Entries.size())
			{
				this->Entries[this->Active].Render();
			}
		}
		ImGui::EndChild();
	}
}
