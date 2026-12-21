///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RiMessage.cpp
/// Description  :  Encoding and decoding of window message parameters for input.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "RiMessage.h"

namespace Raidcore::Engine::Input
{
	LPARAM GetKeyMessageLPARAM(unsigned aVKey, bool aIsDown, bool aIsSystem)
	{
		KeystrokeMessageFlags lp;

		UINT sc = MapVirtualKeyA(aVKey, MAPVK_VK_TO_VSC_EX);

		lp.RepeatCount      = 1;
		lp.ScanCode         = LOBYTE(sc);
		lp.ExtendedFlag     = (HIBYTE(sc) == 0xE0 || HIBYTE(sc) == 0xE1) ? 1 : 0;
		lp.Reserved         = 0;
		lp.ContextCode      = aIsSystem ? 1 : 0;
		lp.PreviousKeyState = aIsDown ? 0 : 1;
		lp.TransitionState  = aIsDown ? 0 : 1;

		return KMFToLParam(lp);
	}

	LPARAM GetKeyMessageLPARAM_ScanCode(unsigned short aScanCode, bool aIsDown, bool aIsSystem)
	{
		KeystrokeMessageFlags lp = GetKeyMessageLPARAM(0, aIsDown, aIsSystem);
		lp.ScanCode     = LOBYTE(aScanCode);
		lp.ExtendedFlag = (HIBYTE(aScanCode) == 0xE0 || HIBYTE(aScanCode) == 0xE1) ? 1 : 0;
		return KMFToLParam(lp);
	}

	WPARAM GetMouseMessageWPARAM(uint32_t aMouseButton, bool aIsCtrl, bool aIsShift, bool aIsDown)
	{
		int lo = 0;
		int ho = 0;

		switch (aMouseButton)
		{
			case MK_LBUTTON:
				lo = aIsDown ? MK_LBUTTON : 0;
				break;
			case MK_RBUTTON:
				lo = aIsDown ? MK_RBUTTON : 0;
				break;
			case MK_MBUTTON:
				lo = aIsDown ? MK_MBUTTON : 0;
				break;
			case MK_XBUTTON1:
				lo = aIsDown ? MK_XBUTTON1 : 0;
				ho = XBUTTON1;
				break;
			case MK_XBUTTON2:
				lo = aIsDown ? MK_XBUTTON2 : 0;
				ho = XBUTTON2;
				break;
		}

		return MAKEWPARAM(
			(aIsCtrl ? MK_CONTROL : 0) | (aIsShift ? MK_SHIFT : 0) | lo,
			ho
		);
	}

	bool IsCursorHidden()
	{
		CURSORINFO curInfo{};
		curInfo.cbSize = sizeof(CURSORINFO);
		GetCursorInfo(&curInfo);
		return !(curInfo.flags & CURSOR_SHOWING);
	}
}
