///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AlMessage.h
/// Description  :  Alert message struct defintion.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <variant>
#include <vector>

#include "AlEnum.h"
#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// AlertPart_t:
	/// 	Literal text, or a display string that is translated when the alert is shown.
	///----------------------------------------------------------------------------------------------------
	using AlertPart_t = std::variant<std::string, CText>;

	///----------------------------------------------------------------------------------------------------
	/// AlertMessage_t Struct
	///----------------------------------------------------------------------------------------------------
	struct AlertMessage_t
	{
		EAlertType               Type;
		std::vector<AlertPart_t> Parts;
		double                   StartTime = 0;
	};
}
