///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  IbBind.cpp
/// Description  :  InputBind struct definition.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "IbBind.h"

#include <windows.h>

namespace Raidcore::Engine::Input
{
	Bind_t Bind_t::FromVKey(EModifiers aModifiers, uint16_t aVKey)
	{
		switch (aVKey)
		{
			case VK_LBUTTON:  { return Bind_t{ aModifiers, EDevice::Mouse, (uint16_t)EMouseButtons::LMB }; }
			case VK_RBUTTON:  { return Bind_t{ aModifiers, EDevice::Mouse, (uint16_t)EMouseButtons::RMB }; }
			case VK_MBUTTON:  { return Bind_t{ aModifiers, EDevice::Mouse, (uint16_t)EMouseButtons::MMB }; }
			case VK_XBUTTON1: { return Bind_t{ aModifiers, EDevice::Mouse, (uint16_t)EMouseButtons::M4 }; }
			case VK_XBUTTON2: { return Bind_t{ aModifiers, EDevice::Mouse, (uint16_t)EMouseButtons::M5 }; }
		}

		/* MAPVK_VK_TO_VSC_EX yields the 0xE0/0xE1 prefix in the high byte, matching the captured scan codes. */
		uint16_t scanCode = static_cast<uint16_t>(MapVirtualKeyW(aVKey, MAPVK_VK_TO_VSC_EX));

		return Bind_t{ aModifiers, EDevice::Keyboard, scanCode };
	}

	bool Bind_t::IsBound() const
	{
		return this->Device != EDevice::None && this->Code != 0;
	}

	bool operator==(const Bind_t& lhs, const Bind_t& rhs)
	{
		return lhs.Modifiers == rhs.Modifiers
			&& lhs.Device == rhs.Device
			&& lhs.Code == rhs.Code;
	}

	bool operator!=(const Bind_t& lhs, const Bind_t& rhs)
	{
		return !(lhs == rhs);
	}
}
