///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ComponentMgr.cpp
/// Description  :  Owns and draws the components of the UI.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ComponentMgr.h"

namespace Raidcore::UI
{
	CComponentMgr::CComponentMgr(UI::CEscapeClosing* aEscapeClosing)
		: EscapeClosing(aEscapeClosing)
	{
	}

	void CComponentMgr::Render()
	{
		for (const std::unique_ptr<IComponent>& component : this->Components)
		{
			component->Render();
		}
	}
}
