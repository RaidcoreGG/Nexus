///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UiStyle.h
/// Description  :  Contains the implementation for UI styles.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "UiEnum.h"

#include "Core/Logging/LogApi.h"
#include "Services/Preferences/PrefSetting.h"
#include "UI/Controls/CtlPalette.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CUiStyle Class
	///----------------------------------------------------------------------------------------------------
	class CUiStyle
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CUiStyle();

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		virtual ~CUiStyle();

		///----------------------------------------------------------------------------------------------------
		/// ApplyStyle:
		/// 	Applies an ImGui style.
		/// 	aValue is either a filename or a code, if the style is EUIStyle::File or EUIStyle::Code.
		///----------------------------------------------------------------------------------------------------
		void ApplyStyle(EUIStyle aStyle = EUIStyle::User, std::string aValue = "");

		Services::CSetting<std::string> UserStyle{ "ImGuiStyle", "" };

		CNexusColors                    NexusColors{};
	};
}
