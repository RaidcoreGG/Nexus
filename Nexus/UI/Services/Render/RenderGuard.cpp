///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RenderGuard.cpp
/// Description  :  Calls addon render callbacks guarded and unwinds the ImGui state a crash left open.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "RenderGuard.h"

#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

#include "Core/Logging/LogApi.h"
#include "Core/Platform/Windows/Exe/ExeGuard.h"
#include "Engine/Diagnostics/ProfileNames.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// ImGuiState_t Struct
	/// 	The ImGui stacks a render callback can leave open: the global ones and those of the window
	/// 	that was current before it.
	///----------------------------------------------------------------------------------------------------
	struct ImGuiState_t
	{
		ImGuiWindow* Window;
		int          WindowStack;
		int          TableStack;
		int          TabBarStack;
		int          GroupStack;
		int          ColorStack;
		int          StyleVarStack;
		int          FontStack;
		int          FocusScopeStack;
		int          IDStack;
		int          TreeDepth;
		int          ItemWidthStack;
		int          TextWrapPosStack;
		int          ItemFlagsStack;
		int          ClipRectStack;
	};

	static ImGuiState_t CaptureState()
	{
		ImGuiContext& g = *GImGui;
		ImGuiWindow* window = g.CurrentWindow;

		return ImGuiState_t{
			window,
			g.CurrentWindowStack.Size,
			g.CurrentTableStack.Size,
			g.CurrentTabBarStack.Size,
			g.GroupStack.Size,
			g.ColorStack.Size,
			g.StyleVarStack.Size,
			g.FontStack.Size,
			g.FocusScopeStack.Size,
			window->IDStack.Size,
			window->DC.TreeDepth,
			window->DC.ItemWidthStack.Size,
			window->DC.TextWrapPosStack.Size,
			g.ItemFlagsStack.Size,
			window->DrawList->_ClipRectStack.Size
		};
	}

	/* EndTabBar would pop an ID of whichever window is current; the ID stacks are unwound per window instead. */
	static void DropTabBars(int aSize)
	{
		ImGuiContext& g = *GImGui;

		while (g.CurrentTabBarStack.Size > aSize)
		{
			g.CurrentTabBarStack.pop_back();
		}

		if (g.CurrentTabBarStack.empty())
		{
			g.CurrentTabBar = nullptr;
			return;
		}

		const ImGuiPtrOrIndex& ref = g.CurrentTabBarStack.back();
		g.CurrentTabBar = ref.Ptr ? static_cast<ImGuiTabBar*>(ref.Ptr) : g.TabBars.GetByIndex(ref.Index);
	}

	static void EndOwnTables(ImGuiWindow* aWindow, int aSize)
	{
		ImGuiContext& g = *GImGui;

		while (g.CurrentTableStack.Size > aSize && g.CurrentTable
			&& (g.CurrentTable->OuterWindow == aWindow || g.CurrentTable->InnerWindow == aWindow))
		{
			ImGui::EndTable();
		}
	}

	/* Like ImGui::ErrorCheckEndFrameRecover, but stops at the captured state instead of the fallback window. */
	static void RestoreState(const ImGuiState_t& aState)
	{
		ImGuiContext& g = *GImGui;

		DropTabBars(aState.TabBarStack);

		while (g.CurrentWindowStack.Size > aState.WindowStack)
		{
			ImGuiWindow* window = g.CurrentWindow;
			const ImGuiStackSizes& begin = window->DC.StackSizesOnBegin;

			EndOwnTables(window, aState.TableStack);

			/* End() asserts that these match the sizes at its Begin(). */
			while (window->DC.TreeDepth > 0)                              { ImGui::TreePop(); }
			while (g.GroupStack.Size > begin.SizeOfGroupStack)            { ImGui::EndGroup(); }
			while (window->IDStack.Size > begin.SizeOfIDStack)            { ImGui::PopID(); }
			while (g.ColorStack.Size > begin.SizeOfColorStack)            { ImGui::PopStyleColor(); }
			while (g.StyleVarStack.Size > begin.SizeOfStyleVarStack)      { ImGui::PopStyleVar(); }
			while (g.FontStack.Size > begin.SizeOfFontStack)              { ImGui::PopFont(); }
			while (g.FocusScopeStack.Size > begin.SizeOfFocusScopeStack)  { ImGui::PopFocusScope(); }

			/* End() pops the popup stack of popups, menus and combos itself. */
			if (window->Flags & ImGuiWindowFlags_ChildWindow)
			{
				ImGui::EndChild();
			}
			else
			{
				ImGui::End();
			}
		}

		ImGuiWindow* window = g.CurrentWindow;

		/* A crash inside ImGui itself may leave the window stack below the captured size. */
		if (window != aState.Window) { return; }

		EndOwnTables(window, aState.TableStack);

		while (window->DC.TreeDepth > aState.TreeDepth)                       { ImGui::TreePop(); }
		while (g.GroupStack.Size > aState.GroupStack)                         { ImGui::EndGroup(); }
		while (window->IDStack.Size > aState.IDStack)                         { ImGui::PopID(); }
		while (g.ColorStack.Size > aState.ColorStack)                         { ImGui::PopStyleColor(); }
		while (g.StyleVarStack.Size > aState.StyleVarStack)                   { ImGui::PopStyleVar(); }
		while (g.FontStack.Size > aState.FontStack)                           { ImGui::PopFont(); }
		while (g.FocusScopeStack.Size > aState.FocusScopeStack)               { ImGui::PopFocusScope(); }
		while (window->DC.ItemWidthStack.Size > aState.ItemWidthStack)        { ImGui::PopItemWidth(); }
		while (window->DC.TextWrapPosStack.Size > aState.TextWrapPosStack)    { ImGui::PopTextWrapPos(); }
		while (g.ItemFlagsStack.Size > aState.ItemFlagsStack)                 { ImGui::PopItemFlag(); }
		while (window->DrawList->_ClipRectStack.Size > aState.ClipRectStack)  { ImGui::PopClipRect(); }
	}

	bool GuardRender(const char* aName, GUI_RENDER aCallback, const char* aChannel)
	{
		ImGuiContext* ctx = ImGui::GetCurrentContext();
		const bool isInFrame = ctx && ctx->WithinFrameScope && ctx->CurrentWindow;

		ImGuiState_t state{};

		if (isInFrame)
		{
			state = CaptureState();
		}

		Core::Windows::Fault_t fault{};

		if (Core::Windows::Guard([aCallback] { aCallback(); }, &fault))
		{
			return true;
		}

		Core::LogCritical(aChannel, "%s of %s crashed. %s", aName, Engine::Diagnostics::GetModuleName(aCallback).c_str(), Core::Windows::ToString(fault).c_str());

		if (isInFrame)
		{
			RestoreState(state);
		}

		return false;
	}
}
