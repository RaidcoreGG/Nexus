///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  AdoApiV4.h
/// Description  :  Addon API Revision 4.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "ApiBase.h"

#include <dxgi.h>

#include "thirdparty/imgui/imgui.h"
#include "Services/Hooking/minhook/mh_hook.h"

#include "ApiV3.h"
#include "UI/Services/Fonts/FontManager.h"

namespace Raidcore::GW2
{
	typedef void (*INPUTBINDS_REGISTERWITHSTRING2)(const char* aIdentifier, Engine::Input::IB_CALLBACK_V2 aInputBindHandler, const char* aInputBind);
	typedef void (*INPUTBINDS_REGISTERWITHSTRUCT2)(const char* aIdentifier, Engine::Input::IB_CALLBACK_V2 aInputBindHandler, InputBindV1_t aInputBind);

	typedef void (*FONTS_GETRELEASE)     (const char* aIdentifier, UI::FONTS_RECEIVECALLBACK aCallback);
	typedef void (*FONTS_ADDFROMFILE)    (const char* aIdentifier, float aFontSize, const char* aFilename, UI::FONTS_RECEIVECALLBACK aCallback, ImFontConfig* aConfig);
	typedef void (*FONTS_ADDFROMRESOURCE)(const char* aIdentifier, float aFontSize, unsigned aResourceID, HMODULE aModule, UI::FONTS_RECEIVECALLBACK aCallback, ImFontConfig* aConfig);
	typedef void (*FONTS_ADDFROMMEMORY)  (const char* aIdentifier, float aFontSize, void* aData, size_t aSize, UI::FONTS_RECEIVECALLBACK aCallback, ImFontConfig* aConfig);

	///----------------------------------------------------------------------------------------------------
	/// AddonAPI4_t Struct
	///----------------------------------------------------------------------------------------------------
	struct AddonAPI4_t : AddonAPI_t
	{
		/* Renderer */
		IDXGISwapChain*                   SwapChain;
		ImGuiContext*                     ImguiContext;
		void*                             ImguiMalloc;
		void*                             ImguiFree;
		GUI_ADDRENDER                     RegisterRender;
		GUI_REMRENDER                     DeregisterRender;

		/* Updater */
		UPDATER_REQUESTUPDATE             RequestUpdate;

		/* Paths */
		IDX_GETGAMEDIR                    GetGameDirectory;
		IDX_GETADDONDIR                   GetAddonDirectory;
		IDX_GETCOMMONDIR                  GetCommonDirectory;

		/* Minhook */
		MINHOOK_CREATE                    CreateHook;
		MINHOOK_REMOVE                    RemoveHook;
		MINHOOK_ENABLE                    EnableHook;
		MINHOOK_DISABLE                   DisableHook;

		/* Logging */
		LOGGER_LOG2                       Log;

		/* GUI Alerts */
		ALERTS_NOTIFY                     SendAlert;

		/* Events */
		EVENTS_RAISE                      RaiseEvent;
		EVENTS_RAISENOTIFICATION          RaiseEventNotification;
		EVENTS_RAISE_TARGETED             RaiseEventTargeted;
		EVENTS_RAISENOTIFICATION_TARGETED RaiseEventNotificationTargeted;
		EVENTS_SUBSCRIBE                  SubscribeEvent;
		EVENTS_SUBSCRIBE                  UnsubscribeEvent;

		/* WndProc */
		WNDPROC_ADDREM                    RegisterWndProc;
		WNDPROC_ADDREM                    DeregisterWndProc;
		WNDPROC_SENDTOGAME                SendWndProcToGameOnly;

		/* InputBinds */
		INPUTBINDS_REGISTERWITHSTRING2    RegisterInputBindWithString;
		INPUTBINDS_REGISTERWITHSTRUCT2    RegisterInputBindWithStruct;
		INPUTBINDS_DEREGISTER             DeregisterInputBind;

		/* DataLink */
		DATALINK_GETRESOURCE              GetResource;
		DATALINK_SHARERESOURCE            ShareResource;

		/* Textures */
		TEXTURES_GET                      GetTexture;
		TEXTURES_GETORCREATEFROMFILE      GetTextureOrCreateFromFile;
		TEXTURES_GETORCREATEFROMRESOURCE  GetTextureOrCreateFromResource;
		TEXTURES_GETORCREATEFROMURL       GetTextureOrCreateFromURL;
		TEXTURES_GETORCREATEFROMMEMORY    GetTextureOrCreateFromMemory;
		TEXTURES_LOADFROMFILE             LoadTextureFromFile;
		TEXTURES_LOADFROMRESOURCE         LoadTextureFromResource;
		TEXTURES_LOADFROMURL              LoadTextureFromURL;
		TEXTURES_LOADFROMMEMORY           LoadTextureFromMemory;

		/* Shortcuts */
		QUICKACCESS_ADDSHORTCUT           AddShortcut;
		QUICKACCESS_GENERIC               RemoveShortcut;
		QUICKACCESS_GENERIC               PushNotification;
		QUICKACCESS_ADDSIMPLE             AddSimpleShortcut;
		QUICKACCESS_GENERIC               RemoveSimpleShortcut;

		/* Localization */
		LOCALIZATION_TRANSLATE            Translate;
		LOCALIZATION_TRANSLATETO          TranslateTo;

		/* Fonts */
		FONTS_GETRELEASE                  GetFont;
		FONTS_GETRELEASE                  ReleaseFont;
		FONTS_ADDFROMFILE                 AddFontFromFile;
		FONTS_ADDFROMRESOURCE             AddFontFromResource;
		FONTS_ADDFROMMEMORY               AddFontFromMemory;
	};
}
