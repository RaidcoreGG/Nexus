///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlSetting.h
/// Description  :  Settings rows: label and hint on the left, the control on the right.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <initializer_list>
#include <vector>

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// SettingColumn_t Struct
	/// 	A control column of settings rows. Title may be nullptr; the column is at least as wide as it.
	///----------------------------------------------------------------------------------------------------
	struct SettingColumn_t
	{
		const char* Title;
		float       Width;
	};

	///----------------------------------------------------------------------------------------------------
	/// CSettingColumns Class
	/// 	Settings rows with several controls, aligned in columns under optional titles:
	/// 	RenderTitles once, then per row BeginRow, Column(i) before each control, EndRow.
	///----------------------------------------------------------------------------------------------------
	class CSettingColumns
	{
		public:
		CSettingColumns(std::initializer_list<SettingColumn_t> aColumns);

		void RenderTitles() const;

		void BeginRow(const char* aLabel, const char* aHint = nullptr);
		void Column(size_t aIndex) const;
		void EndRow() const;

		private:
		std::vector<SettingColumn_t> Columns;
		std::vector<float>           Offsets;
		float                        Width = 0.f;
		float                        RowX  = 0.f;
	};

	///----------------------------------------------------------------------------------------------------
	/// SectionHeader:
	/// 	Renders a dimmed heading above a group of settings.
	///----------------------------------------------------------------------------------------------------
	void SectionHeader(const char* aText);

	///----------------------------------------------------------------------------------------------------
	/// BeginSetting:
	/// 	Starts a settings row: the label and the optional hint, wrapped, on the left, then moves the cursor
	/// 	to the right edge where the control goes and sets the next item width to aControlWidth.
	/// 	aControlWidth 0 picks a width for combos and inputs. Always pair with EndSetting.
	///----------------------------------------------------------------------------------------------------
	void BeginSetting(const char* aLabel, const char* aHint = nullptr, float aControlWidth = 0.f);

	///----------------------------------------------------------------------------------------------------
	/// EndSetting:
	/// 	Ends a settings row with a separator.
	///----------------------------------------------------------------------------------------------------
	void EndSetting();

	///----------------------------------------------------------------------------------------------------
	/// SettingToggle:
	/// 	A settings row with a Toggle. Returns true when the value changed.
	///----------------------------------------------------------------------------------------------------
	bool SettingToggle(const char* aLabel, const char* aHint, bool* aValue);
}
