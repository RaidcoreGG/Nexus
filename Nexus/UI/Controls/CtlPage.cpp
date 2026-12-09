///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlPage.cpp
/// Description  :  Contains the functionality for a page of a window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlPage.h"

namespace Raidcore::UI
{
	const char* IPage::GetTitle() const
	{
		return this->Title.Text();
	}

	const char* IPage::GetIconGlyph() const
	{
		return this->IconGlyph;
	}
}
