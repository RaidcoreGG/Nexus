///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Input.h
/// Description  :  Contains the input handling for the User Interface.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstdint>
#include <windows.h>
#include <imm.h>

#include "Services/Preferences/PrefSetting.h"
#include "Engine/Inputs/InputBinds/IbEnum.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CUiInput Class
	///----------------------------------------------------------------------------------------------------
	class CUiInput
	{
		public:
		enum class EInputType : uint8_t
		{
			Char,
			MouseWheel,
			MouseHWheel
		};

		struct InputEvent_t
		{
			EInputType Type;
			union
			{
				uint32_t Character;
				float WheelX;
				float WheelY;
			};
		};

		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CUiInput();

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CUiInput();

		///----------------------------------------------------------------------------------------------------
		/// WndProc:
		/// 	Returns 0 if message was processed.
		///----------------------------------------------------------------------------------------------------
		UINT WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

		///----------------------------------------------------------------------------------------------------
		/// FlushInput:
		/// 	Flushes the input ring buffer to ImGui.
		///----------------------------------------------------------------------------------------------------
		void FlushInput();

		///----------------------------------------------------------------------------------------------------
		/// SyncTextInput:
		/// 	Wakes the window thread when ImGui starts or stops wanting text input, so the IME is toggled
		/// 	before the next keystroke.
		///----------------------------------------------------------------------------------------------------
		void SyncTextInput(HWND aWindow);

		Services::CSetting<Engine::Input::EModifiers> RequiredModifiers{ "UI_Modifiers", Engine::Input::EModifiers::None };
		Services::CSetting<bool>              FilterClicks     { "UI_ClickingRequiresModifiers", false };

		private:

		#define RING_SIZE 2048u
		#define RING_MASK RING_SIZE - 1

		InputEvent_t Ring[RING_SIZE];

		std::atomic<uint32_t> WriteIndex{ 0 };
		std::atomic<uint32_t> ReadIndex{ 0 };

		/* Window thread. */
		bool                  ImeActive         = false;
		HIMC                  PrevImc           = nullptr;

		/* Render thread. */
		bool                  LastWantTextInput = false;

		///----------------------------------------------------------------------------------------------------
		/// SetImeActive:
		/// 	Associates the default IME context with the window, or restores the game's previous one.
		///----------------------------------------------------------------------------------------------------
		void SetImeActive(HWND aWindow, bool aActive);

		///----------------------------------------------------------------------------------------------------
		/// UpdateImePosition:
		/// 	Moves the IME composition window to the ImGui text cursor.
		///----------------------------------------------------------------------------------------------------
		void UpdateImePosition(HWND aWindow);

		///----------------------------------------------------------------------------------------------------
		/// PushInput:
		/// 	Pushes an input event to the ring buffer.
		///----------------------------------------------------------------------------------------------------
		bool PushInput(const InputEvent_t& aEvent);

		///----------------------------------------------------------------------------------------------------
		/// PopInput:
		/// 	Pops an input event from the ring buffer.
		///----------------------------------------------------------------------------------------------------
		bool PopInput(InputEvent_t& aEvent);
	};
}
