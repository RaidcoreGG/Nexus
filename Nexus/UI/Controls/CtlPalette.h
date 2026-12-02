///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlPalette.h
/// Description  :  Raidcore brand colors and the user's Nexus colors, for what the ImGui style has no color for.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>

#include "imgui/imgui.h"

#include "Services/Preferences/PrefSetting.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// ENexusColor Enumeration
	/// 	Colors Nexus draws with that are not part of the ImGui style, editable by the user.
	///----------------------------------------------------------------------------------------------------
	enum class ENexusColor
	{
		ToggleOn,
		ToggleOff,
		ToggleKnob,
		AddonLoaded,
		AddonNotLoaded,
		AddonDisabled,
		Info,
		Success,
		Warning,
		Error,
		TextOutline,

		COUNT
	};

	/* Defaults as 0xRRGGBBAA, in ENexusColor order. Toggles follow the Nexus style preset, the rest the RC_* tokens. */
	constexpr uint32_t NEXUS_COLOR_DEFAULTS[static_cast<size_t>(ENexusColor::COUNT)] =
	{
		0x0094FFFF, /* ToggleOn,       Nexus accent         */
		0x555555FF, /* ToggleOff,      Nexus scrollbar grab */
		0xFFFFFFFF, /* ToggleKnob,     Nexus text           */
		0x55AA66FF, /* AddonLoaded,    RC_SUCCESS           */
		0x555555FF, /* AddonNotLoaded, RC_DARKGREY          */
		0xAA0000FF, /* AddonDisabled,  RC_ERROR             */
		0x8855EEFF, /* Info,           RC_IMPORTANT         */
		0x55AA66FF, /* Success,        RC_SUCCESS           */
		0xCC8800FF, /* Warning,        RC_WARNING           */
		0xAA0000FF, /* Error,          RC_ERROR             */
		0x00000080  /* TextOutline,    banner text outline  */
	};

	///----------------------------------------------------------------------------------------------------
	/// CNexusColors Class
	/// 	The user's Nexus colors as settings (0xRRGGBBAA). The live instance is what GetNexusColor reads.
	///----------------------------------------------------------------------------------------------------
	class CNexusColors
	{
		public:
		CNexusColors();
		~CNexusColors();

		ImVec4 Get(ENexusColor aColor) const;
		void   Set(ENexusColor aColor, const ImVec4& aValue);
		void   Reset(ENexusColor aColor);
		bool   IsDefault(ENexusColor aColor) const;

		///----------------------------------------------------------------------------------------------------
		/// GetName:
		/// 	Returns the display name of a color.
		///----------------------------------------------------------------------------------------------------
		static CText GetName(ENexusColor aColor);

		private:
		Services::CSetting<uint32_t> ToggleOn      { "ColorToggleOn",       NEXUS_COLOR_DEFAULTS[0] };
		Services::CSetting<uint32_t> ToggleOff     { "ColorToggleOff",      NEXUS_COLOR_DEFAULTS[1] };
		Services::CSetting<uint32_t> ToggleKnob    { "ColorToggleKnob",     NEXUS_COLOR_DEFAULTS[2] };
		Services::CSetting<uint32_t> AddonLoaded   { "ColorAddonLoaded",    NEXUS_COLOR_DEFAULTS[3] };
		Services::CSetting<uint32_t> AddonNotLoaded{ "ColorAddonNotLoaded", NEXUS_COLOR_DEFAULTS[4] };
		Services::CSetting<uint32_t> AddonDisabled { "ColorAddonDisabled",  NEXUS_COLOR_DEFAULTS[5] };
		Services::CSetting<uint32_t> Info          { "ColorInfo",           NEXUS_COLOR_DEFAULTS[6] };
		Services::CSetting<uint32_t> Success       { "ColorSuccess",        NEXUS_COLOR_DEFAULTS[7] };
		Services::CSetting<uint32_t> Warning       { "ColorWarning",        NEXUS_COLOR_DEFAULTS[8] };
		Services::CSetting<uint32_t> Error         { "ColorError",          NEXUS_COLOR_DEFAULTS[9] };
		Services::CSetting<uint32_t> TextOutline   { "ColorTextOutline",    NEXUS_COLOR_DEFAULTS[10] };

		Services::CSetting<uint32_t>&       Setting(ENexusColor aColor);
		const Services::CSetting<uint32_t>& Setting(ENexusColor aColor) const;
	};

	///----------------------------------------------------------------------------------------------------
	/// GetNexusColor:
	/// 	Returns the user's Nexus color, its default if no CNexusColors exists.
	///----------------------------------------------------------------------------------------------------
	ImVec4 GetNexusColor(ENexusColor aColor);

	/* Mirrors the --rc-* tokens of raidcore.gg site.base.css. Everything else comes from the ImGui style. */
	constexpr uint32_t RC_IMPORTANT    = 0x8855EE;
	constexpr uint32_t RC_WARNING      = 0xCC8800;
	constexpr uint32_t RC_ERROR        = 0xAA0000;
	constexpr uint32_t RC_SUCCESS      = 0x55AA66;
	constexpr uint32_t RC_TEXT_MUTED   = 0xA7B0B6;
	constexpr uint32_t RC_BG_CONTENT   = 0x101010;
	constexpr float    RC_BG_CONTENT_A = 0x88 / 255.f;
	constexpr uint32_t RC_DARKGREY     = 0x555555;

	///----------------------------------------------------------------------------------------------------
	/// PaletteColor:
	/// 	Returns a 0xRRGGBB palette color with the given alpha.
	///----------------------------------------------------------------------------------------------------
	inline ImVec4 PaletteColor(uint32_t aRGB, float aAlpha = 1.f)
	{
		return ImVec4(
			((aRGB >> 16) & 0xFF) / 255.f,
			((aRGB >>  8) & 0xFF) / 255.f,
			( aRGB        & 0xFF) / 255.f,
			aAlpha
		);
	}
}
