///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RiMessage.h
/// Description  :  Encoding and decoding of window message parameters for input.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <windows.h>

namespace Raidcore::Engine::Input
{
	///----------------------------------------------------------------------------------------------------
	/// KeystrokeMessageFlags Struct
	/// 	The LPARAM layout of WM_KEYDOWN, WM_KEYUP, WM_SYSKEYDOWN and WM_SYSKEYUP.
	///----------------------------------------------------------------------------------------------------
	struct KeystrokeMessageFlags
	{
		unsigned RepeatCount      : 16;
		unsigned ScanCode         : 8;
		unsigned ExtendedFlag     : 1;
		unsigned Reserved         : 4;
		unsigned ContextCode      : 1;
		unsigned PreviousKeyState : 1;
		unsigned TransitionState  : 1;

		///----------------------------------------------------------------------------------------------------
		/// GetScanCode:
		/// 	Returns the scan code, including the extended key prefix 0xE0.
		///----------------------------------------------------------------------------------------------------
		inline uint16_t GetScanCode()
		{
			uint16_t ret = ScanCode;

			if (ExtendedFlag)
			{
				ret |= 0xE000;
			}

			return ret;
		}

		KeystrokeMessageFlags() = default;
		inline KeystrokeMessageFlags(LPARAM aLParam)
		{
			/* Bit-fields cannot be assigned directly, so cast and copy. */
			KeystrokeMessageFlags tmp = *(KeystrokeMessageFlags*)&aLParam;

			RepeatCount      = tmp.RepeatCount;
			ScanCode         = tmp.ScanCode;
			ExtendedFlag     = tmp.ExtendedFlag;
			Reserved         = tmp.Reserved;
			ContextCode      = tmp.ContextCode;
			PreviousKeyState = tmp.PreviousKeyState;
			TransitionState  = tmp.TransitionState;
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// LParamToKMF:
	/// 	Reinterprets an LPARAM as KeystrokeMessageFlags.
	///----------------------------------------------------------------------------------------------------
	inline KeystrokeMessageFlags& LParamToKMF(LPARAM& aLParam)
	{
		return *(KeystrokeMessageFlags*)&aLParam;
	}

	///----------------------------------------------------------------------------------------------------
	/// KMFToLParam:
	/// 	Reinterprets KeystrokeMessageFlags as an LPARAM.
	///----------------------------------------------------------------------------------------------------
	inline LPARAM& KMFToLParam(KeystrokeMessageFlags& aKmf)
	{
		return *(LPARAM*)&aKmf;
	}

	///----------------------------------------------------------------------------------------------------
	/// GetKeyMessageLPARAM:
	/// 	Creates the LPARAM of a key message for a virtual key.
	///----------------------------------------------------------------------------------------------------
	LPARAM GetKeyMessageLPARAM(unsigned aVKey, bool aIsDown, bool aIsSystem);

	///----------------------------------------------------------------------------------------------------
	/// GetKeyMessageLPARAM_ScanCode:
	/// 	Creates the LPARAM of a key message for a scan code.
	///----------------------------------------------------------------------------------------------------
	LPARAM GetKeyMessageLPARAM_ScanCode(unsigned short aScanCode, bool aIsDown, bool aIsSystem);

	///----------------------------------------------------------------------------------------------------
	/// GetMouseMessageWPARAM:
	/// 	Creates the WPARAM of a mouse button message.
	///----------------------------------------------------------------------------------------------------
	WPARAM GetMouseMessageWPARAM(uint32_t aMouseButton, bool aIsCtrl, bool aIsShift, bool aIsDown);

	///----------------------------------------------------------------------------------------------------
	/// IsCursorHidden:
	/// 	Returns true if the cursor is hidden.
	///----------------------------------------------------------------------------------------------------
	bool IsCursorHidden();
}
