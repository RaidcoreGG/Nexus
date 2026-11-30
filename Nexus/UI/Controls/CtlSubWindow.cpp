///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlSubWindow.cpp
/// Description  :  Contains the functionality for a sub window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlSubWindow.h"

#include "imgui/imgui_extensions.h"
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include "imgui/FontAwesome/IconsFontAwesome7.h"

#include "CtlGlyphButton.h"

namespace Raidcore::UI
{
	void ISubWindow::Render()
	{
		bool anchored = this->IsAnchored;

		if (anchored)
		{
			this->IsPoppedOut = false;
		}

		bool popout = this->IsPopOut();

		if (popout)
		{
			std::string wndName = this->GetDisplayName();

			static float minWidth = 1000.f;
			static float minHeight = 600.f + ImGui::GetFontSize() * 2;

			ImGui::SetNextWindowSize(ImVec2(minWidth, minHeight), ImGuiCond_FirstUseEver);
			ImGui::Begin((wndName + "##" + this->Name).c_str(), &this->IsPoppedOut, ImGuiWindowFlags_NoCollapse);
		}

		float width = ImGui::GetWindowWidth();
		float height = ImGui::GetWindowHeight();

		ImGuiStyle& style = ImGui::GetStyle();

		float btnSz = ImGui::GetFrameHeight();

		ImGuiWindow* wnd = ImGui::GetCurrentWindow();

		ImVec2 btnPos = ImVec2(width - (btnSz + (this->IsPoppedOut ? style.WindowPadding.x : 0)) - (wnd->ScrollbarY ? wnd->ScrollbarSizes.x : 0), wnd->TitleBarHeight() + (this->IsPoppedOut ? style.WindowPadding.y : 0));

		this->RenderContent();

		if (anchored)
		{
			return;
		}

		if (!popout)
		{
			ImGui::SetCursorPos(btnPos);
			if (GlyphButton(ICON_FA_UP_RIGHT_FROM_SQUARE, Lang::Window::PopOutHint.Text()))
			{
				this->IsPoppedOut = !this->IsPoppedOut;
			}
		}

		if (popout)
		{
			ImGui::End();
		}
	}

	void ISubWindow::RenderSubWindows()
	{
		/* nop */
	}

	const char* ISubWindow::GetIconGlyph()
	{
		return this->IconGlyph;
	}

	bool ISubWindow::IsPopOut()
	{
		return this->IsPoppedOut && !this->IsAnchored;
	}

	void ISubWindow::PopIn()
	{
		this->IsPoppedOut = false;
	}

	bool ISubWindow::HasSubWindows()
	{
		return this->IsHost;
	}

	std::string ISubWindow::GetNameID()
	{
		return std::string{ this->GetDisplayName() } + "##" + this->Name;
	}

	bool* ISubWindow::GetVisibleStatePtr()
	{
		return &this->IsPoppedOut;
	}
}
