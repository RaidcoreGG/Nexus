///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ApiNext.h
/// Description  :  Function types of the next addon API revision. Not frozen until a revision uses them.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "ApiV6.h"
#include "UI/Services/Alerts/AlEnum.h"

namespace Raidcore::GW2
{
	typedef void (*INPUTBINDS_REGISTERWITHSTRING3)(const char* aIdentifier, Engine::Input::IB_CALLBACK_V3 aInputBindHandler, const char* aInputBind);
	typedef void (*INPUTBINDS_REGISTERWITHSTRUCT3)(const char* aIdentifier, Engine::Input::IB_CALLBACK_V3 aInputBindHandler, InputBindV1_t aInputBind);
	typedef bool (*INPUTBINDS_INVOKE2)            (const char* aIdentifier, bool aIsRelease);

	typedef Engine::Graphics::Texture_t* (*TEXTURES_GETORCREATEFROMURL2)(const char* aIdentifier, const char* aURL);
	typedef void       (*TEXTURES_LOADFROMURL2)       (const char* aIdentifier, const char* aURL, Engine::Graphics::TEXTURES_RECEIVECALLBACK aCallback);
	typedef Engine::Graphics::Texture_t* (*TEXTURES_GETORCREATEFROMRESOURCE2)(const char* aIdentifier, unsigned aResourceID, const char* aResourceType, HMODULE aModule);
	typedef void       (*TEXTURES_LOADFROMRESOURCE2)       (const char* aIdentifier, unsigned aResourceID, const char* aResourceType, HMODULE aModule, Engine::Graphics::TEXTURES_RECEIVECALLBACK aCallback);

	typedef void (*FONTS_ADDFROMRESOURCE2)(const char* aIdentifier, float aFontSize, unsigned aResourceID, const char* aResourceType, HMODULE aModule, UI::FONTS_RECEIVECALLBACK aCallback, ImFontConfig* aConfig);

	typedef void (*ALERTS_NOTIFY2)(UI::EAlertType aType, const char* aMessage);
}
