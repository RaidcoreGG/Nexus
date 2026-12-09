///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  StyleMgr.h
/// Description  :  Contains the implementation for UI styles.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "Core/Logging/LogApi.h"
#include "Services/Preferences/PrefSetting.h"
#include "UI/Controls/CtlPalette.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// EUIStyle Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EUIStyle : uint32_t
	{
		User,
		Nexus,
		ImGui_Classic,
		ImGui_Light,
		ImGui_Dark,
		File,
		Code
	};

	///----------------------------------------------------------------------------------------------------
	/// CStyleMgr Class
	///----------------------------------------------------------------------------------------------------
	class CStyleMgr
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CStyleMgr();

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		virtual ~CStyleMgr();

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
