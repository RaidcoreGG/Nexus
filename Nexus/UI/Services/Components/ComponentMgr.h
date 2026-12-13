///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ComponentMgr.h
/// Description  :  Owns and draws the components of the UI.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "UI/Controls/CtlComponent.h"
#include "UI/Services/EscapeClosing/EscapeClosing.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CComponentMgr Class
	///----------------------------------------------------------------------------------------------------
	class CComponentMgr
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CComponentMgr(UI::CEscapeClosing* aEscapeClosing);

		///----------------------------------------------------------------------------------------------------
		/// Add:
		/// 	Creates a component and keeps it until the manager is destroyed. Components are drawn in the
		/// 	order they were added. Named components close on escape. Only before the first frame.
		///----------------------------------------------------------------------------------------------------
		template<typename T, typename... Args>
		T* Add(Args&&... aArgs)
		{
			std::unique_ptr<T> component = std::make_unique<T>(std::forward<Args>(aArgs)...);
			T* result = component.get();

			if (!result->GetName().empty())
			{
				this->EscapeClosing->Register(result->GetName().c_str(), result->GetVisibleStatePtr());
			}

			this->Components.push_back(std::move(component));
			return result;
		}

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Renders every component, in the order they were added.
		/// 	- aMarker: Profiler marker each component is measured under, followed by its class.
		///----------------------------------------------------------------------------------------------------
		void Render(std::string_view aMarker);

		private:
		UI::CEscapeClosing*                      EscapeClosing = nullptr;
		std::vector<std::unique_ptr<IComponent>> Components;
	};
}
