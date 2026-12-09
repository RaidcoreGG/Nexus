///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AddonsCommon.h
/// Description  :  Formatting helpers and classification badges shared by the addons window files.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <array>
#include <format>
#include <string>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui.h"

#include "Core/Platform/Common/Time.h"
#include "Host/GW2/Addons/Addon.h"
#include "Host/GW2/Addons/Library/LibAddon.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	/* An unpinned thumbtack is shown tilted, a pinned one upright. */
	constexpr float PIN_UNPINNED_ANGLE = 0.7853982f;

	inline std::string FormatCount(int64_t aCount)
	{
		if (aCount >= 1000000) { return std::format("{:.1f}M", aCount / 1000000.0); }
		if (aCount >= 1000)    { return std::format("{:.1f}k", aCount / 1000.0); }
		return std::to_string(aCount);
	}

	template <typename T>
	inline std::string FormatText(const UI::CText& aText, const T& aValue)
	{
		try
		{
			return std::vformat(aText.Text(), std::make_format_args(aValue));
		}
		catch (...)
		{
			return std::format("{}", aValue);
		}
	}

	inline long long GetDaysSince(long long aTimestamp)
	{
		return (Core::Time::GetTimestamp() - aTimestamp) / (24 * 60 * 60);
	}

	inline std::string FormatUpdated(long long aTimestamp)
	{
		long long days = GetDaysSince(aTimestamp);

		if (days < 1)   { return Lang::Library::UpdatedToday.Text(); }
		if (days < 2)   { return Lang::Library::UpdatedYesterday.Text(); }
		if (days < 30)  { return FormatText(Lang::Library::UpdatedDaysAgo, days); }
		if (days < 60)  { return Lang::Library::UpdatedMonthAgo.Text(); }
		if (days < 365) { return FormatText(Lang::Library::UpdatedMonthsAgo, days / 30); }
		if (days < 730) { return Lang::Library::UpdatedYearAgo.Text(); }
		return FormatText(Lang::Library::UpdatedYearsAgo, days / 365);
	}

	/* Short form for list rows, where the long one does not fit. */
	inline std::string FormatAgo(long long aTimestamp)
	{
		long long days = GetDaysSince(aTimestamp);

		if (days < 1)   { return Lang::Library::AgoToday.Text(); }
		if (days < 30)  { return FormatText(Lang::Library::AgoDays, days); }
		if (days < 365) { return FormatText(Lang::Library::AgoMonths, days / 30); }
		return FormatText(Lang::Library::AgoYears, days / 365);
	}

	/* Why the addon could not be loaded, empty if it did not fail. */
	inline std::string GetLoadErrorText(GW2::CAddon* aAddon)
	{
		switch (aAddon->GetLoadError())
		{
			case GW2::ELoadError::LibraryFailed:       { return Lang::Addons::LoadErrorLibrary.Text(); }
			case GW2::ELoadError::NoInterface:         { return Lang::Addons::LoadErrorNoInterface.Text(); }
			case GW2::ELoadError::MissingRequirements: { return Lang::Addons::LoadErrorMissingRequirements.Text(); }
			case GW2::ELoadError::WrongAPI:            { return FormatText(Lang::Addons::IncompatibleApi, aAddon->GetAPIVersion()); }
			case GW2::ELoadError::Duplicate:           { return Lang::Addons::DuplicateHint.Text(); }
			default:                                   { return ""; }
		}
	}

	struct ClassificationBadge_t
	{
		GW2::ELibraryClassification Flag;
		const char*                 Icon;
		const UI::CText*            Label;
		const UI::CText*            Hint;
	};

	/* The same icons and wording as raidcore.gg. */
	inline const std::array<ClassificationBadge_t, 4>& GetClassificationBadges()
	{
		static const std::array<ClassificationBadge_t, 4> s_Badges =
		{{
			{ GW2::ELibraryClassification::MacroUsage,   ICON_FA_ROBOT,              &Lang::Library::BadgeMacros,       &Lang::Library::MacrosHint       },
			{ GW2::ELibraryClassification::MemoryAccess, ICON_FA_MEMORY,             &Lang::Library::BadgeMemoryAccess, &Lang::Library::MemoryAccessHint },
			{ GW2::ELibraryClassification::GenAIUsage,   ICON_FA_HEXAGON_NODES,      &Lang::Library::BadgeGenAI,        &Lang::Library::GenAIHint        },
			{ GW2::ELibraryClassification::Modification, ICON_FA_SCREWDRIVER_WRENCH, &Lang::Library::BadgeModification, &Lang::Library::ModificationHint }
		}};

		return s_Badges;
	}

	inline float GetButtonWidth()
	{
		return ImGui::CalcTextSize("############").x + ImGui::GetStyle().FramePadding.x * 2;
	}
}
