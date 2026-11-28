///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UiInput.cpp
/// Description  :  Contains the input handling for the User Interface.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "UiInput.h"

#include <cstdint>

#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include "Engine/Inputs/RawInput/RiMessage.h"

namespace Raidcore::UI
{
	CUiInput::CUiInput()
	{
	}

	CUiInput::~CUiInput()
	{
	}

	UINT CUiInput::WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		ImGuiIO& io = ImGui::GetIO();

		Engine::Input::EModifiers activeModifiers = Engine::Input::EModifiers::None;
		if (GetAsyncKeyState(VK_MENU))
		{
			activeModifiers |= Engine::Input::EModifiers::Alt;
		}
		if (GetAsyncKeyState(VK_CONTROL))
		{
			activeModifiers |= Engine::Input::EModifiers::Ctrl;
		}
		if (GetAsyncKeyState(VK_SHIFT))
		{
			activeModifiers |= Engine::Input::EModifiers::Shift;
		}

		const Engine::Input::EModifiers requiredModifiers = this->RequiredModifiers.Get();
		const bool              filterClicks      = this->FilterClicks.Get();

		bool reqModsDown = (requiredModifiers & activeModifiers) == requiredModifiers;

		switch (uMsg)
		{
			/* Don't relay mouse movement to ImGui, if the cursor is hidden. */
			case WM_MOUSEMOVE:
			{
				if (!Engine::Input::IsCursorHidden())
				{
					io.MousePos = ImVec2(static_cast<float>(LOWORD(lParam)), static_cast<float>(HIWORD(lParam)));
				}
				break;
			}

			/* LMB and RMB. */
			case WM_LBUTTONDBLCLK: [[fallthrough]];
			case WM_LBUTTONDOWN:
			{
				if (io.WantCaptureMouse && !Engine::Input::IsCursorHidden())
				{
					if (!filterClicks)
					{
						io.MouseDown[0] = true;
						return 0;
					}
					else if (filterClicks && reqModsDown)
					{
						io.MouseDown[0] = true;
						return 0;
					}
					break;
				}
				else //if (!io.WantCaptureMouse)
				{
					ImGui::ClearActiveID();
				}
				break;
			}
			case WM_RBUTTONDBLCLK: [[fallthrough]];
			case WM_RBUTTONDOWN:
			{
				if (io.WantCaptureMouse && !Engine::Input::IsCursorHidden())
				{
					if (!filterClicks)
					{
						io.MouseDown[1] = true;
						return 0;
					}
					else if (filterClicks && reqModsDown)
					{
						io.MouseDown[1] = true;
						return 0;
					}
					break;
				}
				break;
			}

			/* Always pass through LMB and RMB releases. */
			case WM_LBUTTONUP:
			{
				io.MouseDown[0] = false;
				break;
			}
			case WM_RBUTTONUP:
			{
				io.MouseDown[1] = false;
				break;
			}

			/* Scrollwheel only when ImGui wants to capture and the cursor isn't hidden. */
			case WM_MOUSEWHEEL:
			{
				if (io.WantCaptureMouse && !Engine::Input::IsCursorHidden())
				{
					this->PushInput({
						.Type = EInputType::MouseWheel,
						.WheelY = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA)
					});
					return 0;
				}
				break;
			}
			case WM_MOUSEHWHEEL:
			{
				if (io.WantCaptureMouse && !Engine::Input::IsCursorHidden())
				{
					this->PushInput({
						.Type = EInputType::MouseHWheel,
						.WheelX = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA)
					});
					return 0;
				}
				break;
			}

			/* Keys. */
			case WM_KEYDOWN: [[fallthrough]];
			case WM_SYSKEYDOWN:
			{
				if (io.WantTextInput)
				{
					if (wParam < 256)
					{
						io.KeysDown[wParam] = true;
					}
					return 0;
				}
				break;
			}
			case WM_KEYUP: [[fallthrough]];
			case WM_SYSKEYUP:
			{
				if (wParam < 256)
				{
					io.KeysDown[wParam] = false;
				}
				break;
			}

			/* Text input. */
			case WM_CHAR:
			{
				if (io.WantTextInput)
				{
					// You can also use ToAscii()+GetKeyboardState() to retrieve characters.
					if (wParam > 0 && wParam < 0x10000)
					{
						this->PushInput({
							.Type = EInputType::Char,
							.Character = static_cast<uint32_t>(wParam)
						});
					}
					return 0;
				}
				break;
			}
		}

		return uMsg;
	}

	void CUiInput::FlushInput()
	{
		InputEvent_t event;

		while (this->PopInput(event))
		{
			switch (event.Type)
			{
				case EInputType::Char:
					ImGui::GetIO().AddInputCharacter(event.Character);
					break;

				case EInputType::MouseWheel:
					ImGui::GetIO().MouseWheel += event.WheelY;
					break;
				case EInputType::MouseHWheel:
					ImGui::GetIO().MouseWheelH += event.WheelX;
					break;
			}
		}
	}

	bool CUiInput::PushInput(const InputEvent_t& aEvent)
	{
		const uint32_t write = this->WriteIndex.load(std::memory_order::relaxed);
		const uint32_t next = (write + 1) & RING_MASK;

		// Queue full.
		if (next == this->ReadIndex.load(std::memory_order::acquire))
			return false;

		this->Ring[write] = aEvent;

		this->WriteIndex.store(next, std::memory_order::release);
		return true;
	}

	bool CUiInput::PopInput(InputEvent_t& aEvent)
	{
		const uint32_t read = this->ReadIndex.load(std::memory_order::relaxed);

		if (read == this->WriteIndex.load(std::memory_order::acquire))
			return false;

		aEvent = this->Ring[read];

		this->ReadIndex.store((read + 1) & RING_MASK, std::memory_order::release);
		return true;
	}
}
