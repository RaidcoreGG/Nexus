///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlSetting.cpp
/// Description  :  Settings rows: label and hint on the left, the control on the right.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlSetting.h"

#include <algorithm>

#include "imgui/imgui.h"

#include "CtlToggle.h"

namespace Raidcore::UI
{
	void SectionHeader(const char* aText)
	{
		ImGui::Spacing();
		ImGui::TextDisabled("%s", aText);
		ImGui::Spacing();
	}

	void BeginSetting(const char* aLabel, const char* aHint, float aControlWidth)
	{
		ImGuiStyle& style = ImGui::GetStyle();

		float avail        = ImGui::GetContentRegionAvail().x;
		float controlWidth = aControlWidth > 0.f
			? aControlWidth
			: (std::min)(avail * 0.4f, ImGui::GetFontSize() * 16.f);
		float startX       = ImGui::GetCursorPosX();
		float controlX     = startX + avail - controlWidth;

		ImGui::PushID(aLabel);

		ImGui::BeginGroup();
		ImGui::PushTextWrapPos(controlX - style.ItemSpacing.x);
		ImGui::TextWrapped("%s", aLabel);

		if (aHint && aHint[0])
		{
			ImGui::PushStyleColor(ImGuiCol_Text, style.Colors[ImGuiCol_TextDisabled]);
			ImGui::TextWrapped("%s", aHint);
			ImGui::PopStyleColor();
		}

		ImGui::PopTextWrapPos();
		ImGui::EndGroup();

		ImGui::SameLine();
		ImGui::SetCursorPosX(controlX);
		ImGui::SetNextItemWidth(controlWidth);
	}

	void EndSetting()
	{
		ImGui::Separator();
		ImGui::PopID();
	}

	CSettingColumns::CSettingColumns(std::initializer_list<SettingColumn_t> aColumns)
		: Columns(aColumns)
	{
		float spacing = ImGui::GetStyle().ItemSpacing.x;

		for (SettingColumn_t& column : this->Columns)
		{
			if (column.Title)
			{
				column.Width = (std::max)(column.Width, ImGui::CalcTextSize(column.Title).x);
			}

			this->Offsets.push_back(this->Width + (this->Offsets.empty() ? 0.f : spacing));
			this->Width = this->Offsets.back() + column.Width;
		}
	}

	void CSettingColumns::RenderTitles() const
	{
		float startX = ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x - this->Width;

		bool isFirst = true;

		for (size_t i = 0; i < this->Columns.size(); i++)
		{
			if (!this->Columns[i].Title) { continue; }

			if (!isFirst) { ImGui::SameLine(); }
			isFirst = false;

			ImGui::SetCursorPosX(startX + this->Offsets[i]);
			ImGui::TextDisabled("%s", this->Columns[i].Title);
		}

		ImGui::Separator();
	}

	void CSettingColumns::BeginRow(const char* aLabel, const char* aHint)
	{
		BeginSetting(aLabel, aHint, this->Width);
		this->RowX = ImGui::GetCursorPosX();
	}

	void CSettingColumns::Column(size_t aIndex) const
	{
		if (aIndex > 0)
		{
			ImGui::SameLine();
		}

		ImGui::SetCursorPosX(this->RowX + this->Offsets[aIndex]);
		ImGui::SetNextItemWidth(this->Columns[aIndex].Width);
	}

	void CSettingColumns::EndRow() const
	{
		EndSetting();
	}

	bool SettingToggle(const char* aLabel, const char* aHint, bool* aValue)
	{
		BeginSetting(aLabel, aHint, CalcToggleWidth());
		bool isChanged = Toggle("##Toggle", aValue);
		EndSetting();

		return isChanged;
	}
}
