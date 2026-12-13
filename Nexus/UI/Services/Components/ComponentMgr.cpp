///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ComponentMgr.cpp
/// Description  :  Owns and draws the components of the UI.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ComponentMgr.h"

#include <string>

#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"

namespace Raidcore::UI
{
	CComponentMgr::CComponentMgr(UI::CEscapeClosing* aEscapeClosing)
		: EscapeClosing(aEscapeClosing)
	{
	}

	void CComponentMgr::Render(std::string_view aMarker)
	{
		for (const std::unique_ptr<IComponent>& component : this->Components)
		{
			PROFILE_SCOPE(std::string(aMarker) + "/" + Engine::Diagnostics::GetTypeName(*component));
			component->Render();
		}
	}
}
