///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlComponent.h
/// Description  :  Contains the base of everything CUiContext draws.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// IComponent Interface Class
	/// 	A top-level UI component drawn by CUiContext: HUD elements and windows.
	///----------------------------------------------------------------------------------------------------
	class IComponent
	{
		public:
		virtual ~IComponent() = default;

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Renders the component.
		///----------------------------------------------------------------------------------------------------
		virtual void Render() = 0;

		///----------------------------------------------------------------------------------------------------
		/// GetName:
		/// 	Returns the ImGui name of the window. Empty if Escape does not close the component.
		///----------------------------------------------------------------------------------------------------
		const std::string& GetName() const;

		///----------------------------------------------------------------------------------------------------
		/// GetVisibleStatePtr:
		/// 	Returns a pointer to the visible state bool.
		///----------------------------------------------------------------------------------------------------
		bool* GetVisibleStatePtr();

		protected:
		std::string Name;
		bool        IsVisible = false;
	};
}
