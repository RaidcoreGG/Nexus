///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Input.cpp
/// Description  :  Contains the input handling for the User Interface.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Input.h"

#include <cfloat>
#include <cstdint>
#include <string>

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

		if (io.WantTextInput != this->ImeActive)
		{
			this->SetImeActive(hWnd, io.WantTextInput);
		}

		if (this->ImeActive)
		{
			switch (uMsg)
			{
				case WM_IME_STARTCOMPOSITION:
				case WM_IME_COMPOSITION:
				case WM_IME_NOTIFY:
				case WM_KEYDOWN:
				case WM_KEYUP:
					this->RefreshCandidates(hWnd);
					break;
			}
		}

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
					/* The IME is composing; the real key is never released as VK_PROCESSKEY. */
					if (wParam < 256 && wParam != VK_PROCESSKEY)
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

			/* IME. The game must not see these while ImGui owns text input. */
			case WM_IME_STARTCOMPOSITION:
			{
				if (io.WantTextInput)
				{
					this->UpdateImePosition(hWnd);
					DefWindowProcA(hWnd, uMsg, wParam, lParam);
					return 0;
				}
				break;
			}
			case WM_IME_COMPOSITION:
			{
				if (io.WantTextInput)
				{
					this->UpdateImePosition(hWnd);

					if (lParam & GCS_RESULTSTR)
					{
						if (HIMC himc = ImmGetContext(hWnd))
						{
							/* Read as UTF-16 regardless of the ANSI window procedure and system code page. */
							const LONG bytes = ImmGetCompositionStringW(himc, GCS_RESULTSTR, nullptr, 0);

							if (bytes > 0)
							{
								std::wstring result(static_cast<size_t>(bytes) / sizeof(wchar_t), L'\0');
								ImmGetCompositionStringW(himc, GCS_RESULTSTR, result.data(), bytes);

								for (wchar_t unit : result)
								{
									this->PushInput({
										.Type = EInputType::Char,
										.Character = static_cast<uint32_t>(unit)
									});
								}
							}

							ImmReleaseContext(hWnd, himc);
						}

						/* Without the result flags DefWindowProc still updates the IME UI but posts no WM_IME_CHAR. */
						lParam &= ~(GCS_RESULTSTR | GCS_RESULTCLAUSE | GCS_RESULTREADSTR | GCS_RESULTREADCLAUSE);
					}

					DefWindowProcA(hWnd, uMsg, wParam, lParam);
					return 0;
				}
				break;
			}
			/* The candidate list is drawn with ImGui; the game runs TSF UI-less, so the IME draws none anyway. */
			case WM_IME_SETCONTEXT:
			{
				if (io.WantTextInput)
				{
					DefWindowProcA(hWnd, uMsg, wParam, lParam & ~ISC_SHOWUIALLCANDIDATEWINDOW);
					return 0;
				}
				break;
			}
			case WM_IME_NOTIFY:
			{
				if (io.WantTextInput)
				{
					switch (wParam)
					{
						case IMN_OPENCANDIDATE: [[fallthrough]];
						case IMN_CHANGECANDIDATE:
							break;
						case IMN_CLOSECANDIDATE:
							this->ClearCandidates();
							break;
						default:
							DefWindowProcA(hWnd, uMsg, wParam, lParam);
							break;
					}
					return 0;
				}
				break;
			}
			case WM_IME_ENDCOMPOSITION:
			{
				if (io.WantTextInput)
				{
					this->ClearCandidates();
					DefWindowProcA(hWnd, uMsg, wParam, lParam);
					return 0;
				}
				break;
			}
			case WM_IME_CHAR:
			{
				if (io.WantTextInput)
				{
					return 0;
				}
				break;
			}
		}

		return uMsg;
	}

	void CUiInput::SyncTextInput(HWND aWindow)
	{
		const bool wantTextInput = ImGui::GetIO().WantTextInput;

		if (wantTextInput == this->LastWantTextInput) { return; }

		this->LastWantTextInput = wantTextInput;

		PostMessageA(aWindow, WM_NULL, 0, 0);
	}

	void CUiInput::SetImeActive(HWND aWindow, bool aActive)
	{
		this->ImeActive = aActive;

		if (aActive)
		{
			this->PrevImc = ImmAssociateContext(aWindow, nullptr);
			ImmAssociateContextEx(aWindow, nullptr, IACE_DEFAULT);
		}
		else
		{
			ImmAssociateContext(aWindow, this->PrevImc);
			this->PrevImc = nullptr;
			this->ClearCandidates();
		}
	}

	void CUiInput::UpdateImePosition(HWND aWindow)
	{
		ImGuiContext* ctx = ImGui::GetCurrentContext();

		if (!ctx || ctx->PlatformImePos.x == FLT_MAX) { return; }

		/* Unsynchronized read of the render thread's position; a torn value only misplaces the window for one message. */
		const ImVec2 pos = ctx->PlatformImePos;

		if (HIMC himc = ImmGetContext(aWindow))
		{
			COMPOSITIONFORM cf{};
			cf.dwStyle        = CFS_FORCE_POSITION;
			cf.ptCurrentPos.x = static_cast<LONG>(pos.x);
			cf.ptCurrentPos.y = static_cast<LONG>(pos.y);
			ImmSetCompositionWindow(himc, &cf);
			ImmReleaseContext(aWindow, himc);
		}
	}

	void CUiInput::RefreshCandidates(HWND aWindow)
	{
		ImeCandidates_t candidates = QueryImeCandidates(aWindow);

		const std::lock_guard<std::mutex> lock(this->CandidatesMutex);
		this->Candidates = std::move(candidates);
	}

	void CUiInput::ClearCandidates()
	{
		const std::lock_guard<std::mutex> lock(this->CandidatesMutex);
		this->Candidates = {};
	}

	void CUiInput::RenderCandidates()
	{
		ImGuiContext* ctx = ImGui::GetCurrentContext();

		if (!ctx || !ctx->IO.WantTextInput || ctx->PlatformImePos.x == FLT_MAX) { return; }

		ImeCandidates_t candidates;
		{
			const std::lock_guard<std::mutex> lock(this->CandidatesMutex);
			candidates = this->Candidates;
		}

		RenderImeCandidates(candidates, ctx->PlatformImePos);
	}

	void CUiInput::FlushInput()
	{
		InputEvent_t event;

		while (this->PopInput(event))
		{
			switch (event.Type)
			{
				case EInputType::Char:
					ImGui::GetIO().AddInputCharacterUTF16(static_cast<ImWchar16>(event.Character));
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
