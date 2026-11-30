///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptStyleEditor.h
/// Description  :  Style editor pages of the options: sizes, colors and rendering of the ImGui style.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "imgui/imgui.h"

#include "OptStyleSession.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// COptStyleEditor Class
	///----------------------------------------------------------------------------------------------------
	class COptStyleEditor
	{
		public:
		COptStyleEditor(StyleSession_t* aSession);

		void RenderSizes();
		void RenderColors();
		void RenderRendering();

		private:
		StyleSession_t* Session;
		ImGuiTextFilter ColorFilter;

		void SliderRow(const char* aName, float* aValue, float aMin, float aMax, const char* aFormat = "%.0f");
		void SliderRow2(const char* aName, ImVec2* aValue, float aMin, float aMax, const char* aFormat = "%.0f", const char* aHint = nullptr);
	};
}
