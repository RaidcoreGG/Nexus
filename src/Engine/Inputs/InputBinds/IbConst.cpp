///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  IbConst.cpp
/// Description  :  Constant data for InputBinds.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "IbConst.h"

#include <windows.h>
#include <unordered_map>

#include "Engine/Inputs/RawInput/RiMessage.h"
#include "Core/Basics/Str.h"

namespace Raidcore::Engine::Input
{
	Bind_t IBFromString(std::string aInputBind)
	{
		Bind_t ib{};

		if (Core::Str::ToLower(aInputBind) == "(null)") { return ib; }

		aInputBind = Core::Str::ToUpper(aInputBind);
		std::string delimiter = "+";

		size_t pos = 0;
		std::string token;
		while ((pos = aInputBind.find(delimiter)) != std::string::npos)
		{
			token = aInputBind.substr(0, pos);
			aInputBind.erase(0, pos + delimiter.length());

			if (token == "ALT")
			{
				ib.Modifiers |= EModifiers::Alt;
			}
			else if (token == "CTRL")
			{
				ib.Modifiers |= EModifiers::Ctrl;
			}
			else if (token == "SHIFT")
			{
				ib.Modifiers |= EModifiers::Shift;
			}
		}

		if (aInputBind == "LMB")
		{
			ib.Device = EDevice::Mouse;
			ib.Code = (unsigned short)EMouseButtons::LMB;
		}
		else if (aInputBind == "RMB")
		{
			ib.Device = EDevice::Mouse;
			ib.Code = (unsigned short)EMouseButtons::RMB;
		}
		else if (aInputBind == "MMB")
		{
			ib.Device = EDevice::Mouse;
			ib.Code = (unsigned short)EMouseButtons::MMB;
		}
		else if (aInputBind == "M4")
		{
			ib.Device = EDevice::Mouse;
			ib.Code = (unsigned short)EMouseButtons::M4;
		}
		else if (aInputBind == "M5")
		{
			ib.Device = EDevice::Mouse;
			ib.Code = (unsigned short)EMouseButtons::M5;
		}
		else
		{
			ib.Device = EDevice::Keyboard;

			static std::unordered_map<std::string, unsigned short> s_ScancodeLUT;
			static bool s_IsLUTBuilt = []
			{
				for (long long i = 0; i <= 255; i++)
				{
					/* create key msg lparam */
					KeystrokeMessageFlags key{};
					key.ScanCode = i;

					/* get the scancode (current i) */
					{
						char buff[256]{};
						GetKeyNameTextA(static_cast<LONG>(KMFToLParam(key)), buff, sizeof(buff));
						s_ScancodeLUT.emplace(buff, key.GetScanCode());
					}

					key.ExtendedFlag = 1;

					/* get the scancode again, but this time with the extended flag */
					{
						char buff[256]{};
						GetKeyNameTextA(static_cast<LONG>(KMFToLParam(key)), buff, sizeof(buff));
						s_ScancodeLUT.emplace(buff, key.GetScanCode());
					}
				};
				return true;
			}();

			auto it = s_ScancodeLUT.find(aInputBind);

			if (it != s_ScancodeLUT.end())
			{
				ib.Code = it->second;
			}
		}

		return ib;
	}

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
