///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlComponent.cpp
/// Description  :  Contains the functionality for a window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlComponent.h"

namespace Raidcore::UI
{
	const std::string& IComponent::GetName() const
	{
		return this->Name;
	}

	bool* IComponent::GetVisibleStatePtr()
	{
		return &this->IsVisible;
	}
}
