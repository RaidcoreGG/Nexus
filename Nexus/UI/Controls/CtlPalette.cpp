///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlPalette.cpp
/// Description  :  Raidcore brand colors and the user's Nexus colors, for what the ImGui style has no color for.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlPalette.h"

#include "imgui/imgui_internal.h"

namespace Raidcore::UI
{
	static CNexusColors* s_NexusColors = nullptr;

	static ImVec4 FromRGBA(uint32_t aRGBA)
	{
		return ImVec4(
			((aRGBA >> 24) & 0xFF) / 255.f,
			((aRGBA >> 16) & 0xFF) / 255.f,
			((aRGBA >>  8) & 0xFF) / 255.f,
			( aRGBA        & 0xFF) / 255.f
		);
	}

	static uint32_t ToRGBA(const ImVec4& aColor)
	{
		auto channel = [](float aValue) { return static_cast<uint32_t>(ImSaturate(aValue) * 255.f + 0.5f); };

		return (channel(aColor.x) << 24) | (channel(aColor.y) << 16) | (channel(aColor.z) << 8) | channel(aColor.w);
	}

	CNexusColors::CNexusColors()
	{
		s_NexusColors = this;
	}

	CNexusColors::~CNexusColors()
	{
		if (s_NexusColors == this)
		{
			s_NexusColors = nullptr;
		}
	}

	ImVec4 CNexusColors::Get(ENexusColor aColor) const
	{
		return FromRGBA(this->Setting(aColor).Get());
	}

	void CNexusColors::Set(ENexusColor aColor, const ImVec4& aValue)
	{
		this->Setting(aColor).Set(ToRGBA(aValue));
	}

	void CNexusColors::Reset(ENexusColor aColor)
	{
		Services::CSetting<uint32_t>& setting = this->Setting(aColor);
		setting.Set(setting.GetDefault());
	}

	bool CNexusColors::IsDefault(ENexusColor aColor) const
	{
		const Services::CSetting<uint32_t>& setting = this->Setting(aColor);
		return setting.Get() == setting.GetDefault();
	}

	CText CNexusColors::GetName(ENexusColor aColor)
	{
		switch (aColor)
		{
			case ENexusColor::ToggleOn:       { return Lang::Options::NexusColors::ToggleOn; }
			case ENexusColor::ToggleOff:      { return Lang::Options::NexusColors::ToggleOff; }
			case ENexusColor::ToggleKnob:     { return Lang::Options::NexusColors::ToggleKnob; }
			case ENexusColor::AddonLoaded:    { return Lang::Options::NexusColors::AddonLoaded; }
			case ENexusColor::AddonNotLoaded: { return Lang::Options::NexusColors::AddonNotLoaded; }
			case ENexusColor::AddonDisabled:  { return Lang::Options::NexusColors::AddonDisabled; }
			case ENexusColor::Info:           { return Lang::Options::NexusColors::Info; }
			case ENexusColor::Success:        { return Lang::Options::NexusColors::Success; }
			case ENexusColor::Warning:        { return Lang::Options::NexusColors::Warning; }
			case ENexusColor::Error:          { return Lang::Options::NexusColors::Error; }
			case ENexusColor::TextOutline:    { return Lang::Options::NexusColors::TextOutline; }
			default:                          { return CText{}; }
		}
	}

	Services::CSetting<uint32_t>& CNexusColors::Setting(ENexusColor aColor)
	{
		return const_cast<Services::CSetting<uint32_t>&>(static_cast<const CNexusColors*>(this)->Setting(aColor));
	}

	const Services::CSetting<uint32_t>& CNexusColors::Setting(ENexusColor aColor) const
	{
		switch (aColor)
		{
			case ENexusColor::ToggleOn:       { return this->ToggleOn; }
			case ENexusColor::ToggleOff:      { return this->ToggleOff; }
			case ENexusColor::ToggleKnob:     { return this->ToggleKnob; }
			case ENexusColor::AddonLoaded:    { return this->AddonLoaded; }
			case ENexusColor::AddonNotLoaded: { return this->AddonNotLoaded; }
			case ENexusColor::AddonDisabled:  { return this->AddonDisabled; }
			case ENexusColor::Info:           { return this->Info; }
			case ENexusColor::Success:        { return this->Success; }
			case ENexusColor::Warning:        { return this->Warning; }
			case ENexusColor::Error:          { return this->Error; }
			default:                          { return this->TextOutline; }
		}
	}

	ImVec4 GetNexusColor(ENexusColor aColor)
	{
		if (s_NexusColors)
		{
			return s_NexusColors->Get(aColor);
		}

		return FromRGBA(NEXUS_COLOR_DEFAULTS[static_cast<size_t>(aColor)]);
	}
}
