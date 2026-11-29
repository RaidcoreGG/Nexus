///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UiBindText.cpp
/// Description  :  Display text of InputBinds.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "UiBindText.h"

#include <windows.h>

#include "Engine/Inputs/RawInput/RiMessage.h"
#include "Core/Basics/Str.h"

namespace Raidcore::UI
{
	using namespace Engine::Input;

	std::string IBToString(const Bind_t& aInputBind, bool aPadded)
	{
		if (aInputBind.Device == EDevice::None) { return "(null)"; }
		if (aInputBind.Device == EDevice::Mouse && aInputBind.Code == 0) { return "(null)"; }
		if (aInputBind.Device == EDevice::Keyboard
			&& !aInputBind.Code
			&& aInputBind.Modifiers == EModifiers::None)
		{
			return "(null)";
		}

		char buff[100]{};
		std::string str;

		if ((aInputBind.Modifiers & EModifiers::Alt) == EModifiers::Alt)
		{
			GetKeyNameTextA(MapVirtualKeyA(VK_MENU, MAPVK_VK_TO_VSC) << 16, buff, 100);
			str.append(buff);
			str.append(aPadded ? " + " : "+");
		}

		if ((aInputBind.Modifiers & EModifiers::Ctrl) == EModifiers::Ctrl)
		{
			GetKeyNameTextA(MapVirtualKeyA(VK_CONTROL, MAPVK_VK_TO_VSC) << 16, buff, 100);
			str.append(buff);
			str.append(aPadded ? " + " : "+");
		}

		if ((aInputBind.Modifiers & EModifiers::Shift) == EModifiers::Shift)
		{
			GetKeyNameTextA(MapVirtualKeyA(VK_SHIFT, MAPVK_VK_TO_VSC) << 16, buff, 100);
			str.append(buff);
			str.append(aPadded ? " + " : "+");
		}

		if (aInputBind.Device == EDevice::Keyboard)
		{
			GetKeyNameTextA(static_cast<LONG>(GetKeyMessageLPARAM_ScanCode(aInputBind.Code, false, false)), buff, 100);
			str.append(buff);
		}
		else if (aInputBind.Device == EDevice::Mouse)
		{
			switch ((EMouseButtons)aInputBind.Code)
			{
				case EMouseButtons::LMB:
				{
					str.append("LMB");
					break;
				}
				case EMouseButtons::RMB:
				{
					str.append("RMB");
					break;
				}
				case EMouseButtons::MMB:
				{
					str.append("MMB");
					break;
				}
				case EMouseButtons::M4:
				{
					str.append("M4");
					break;
				}
				case EMouseButtons::M5:
				{
					str.append("M5");
					break;
				}
			}
		}

		str = Core::Str::ToUpper(str);

		return Core::Str::ConvertMBToUTF8(str);
	}
}
