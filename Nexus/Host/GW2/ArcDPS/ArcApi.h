///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcApi.h
/// Description  :  API to call native ArcDPS functions.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <vector>
#include <windows.h>

#include "ArcEnum.h"
#include "ArcEvents.h"
#include "ArcExtensionDef.h"
#include "ArcNotify.h"
#include "Core/Logging/LogChannel.h"
#include "Engine/Graphics/Renderer/RdrWindowNotify.h"
#include "Engine/Loader/Loader.h"
#include "Engine/Runtime/Paths.h"
#include "Host/GW2/Addons/AddNotify.h"

struct ImVec4;

namespace Raidcore::GW2::ArcDPS
{
	/* How long ArcDPS has to find Nexus in the game directory, before Nexus adds itself. */
	constexpr const std::chrono::seconds BRIDGE_REGISTER_DELAY = std::chrono::seconds(5);

	///----------------------------------------------------------------------------------------------------
	/// UiFlags_t Struct
	///----------------------------------------------------------------------------------------------------
	struct UiFlags_t
	{
		uint64_t IsHidden     : 1;
		uint64_t AlwaysDraw   : 1;
		uint64_t MoveLocked   : 1;
		uint64_t ClickLocked  : 1;
		uint64_t CloseWithEsc : 1;
	};

	///----------------------------------------------------------------------------------------------------
	/// Modifiers_t Struct
	///----------------------------------------------------------------------------------------------------
	struct Modifiers_t
	{
		uint16_t Mod1;
		uint16_t Mod2;
		uint16_t ModMulti;
		uint16_t _PAD;
	};

	///----------------------------------------------------------------------------------------------------
	/// Colors_t Struct
	/// 	Color arrays owned by ArcDPS, nullptr if it is not loaded.
	///----------------------------------------------------------------------------------------------------
	struct Colors_t
	{
		ImVec4* Core;
		ImVec4* ProfessionBase;
		ImVec4* ProfessionHighlight;
		ImVec4* SubgroupBase;
		ImVec4* SubgroupHighlight;
	};

	/* e0 */
	typedef wchar_t*      (*PFN_GETARCDPSINIPATH)();

	/* e3 */
	typedef void          (*PFN_LOGFILE)         (char* aMessage);

	/* e5 */
	typedef void          (*PFN_GETCOLORS)       (Colors_t* aOutColors);

	/* e6 */
	typedef UiFlags_t     (*PFN_GETUIFLAGS)      ();

	/* e7 */
	typedef Modifiers_t   (*PFN_GETMODIFIERS)    ();

	/* e8 */
	typedef void          (*PFN_LOGWINDOW)       (char* aMessage);

	/* e9 */
	typedef void          (*PFN_ADDEVENT)        (CombatEvent_t* aEvent, uint32_t aSignature);

	/* e10 */
	typedef void          (*PFN_ADDCOMBATEVENT)  (CombatEvent_t* aEvent, uint32_t aSignature);

	/* addextension2 */
	typedef EAddExtResult (*PFN_ADDEXTENSION2)   (HMODULE aModule);

	/* removeextension2 */
	typedef HMODULE       (*PFN_REMOVEEXTENSION2)(uint32_t aSignature);

	typedef void          (*PFN_RECEIVEEXTENSION)(ExtensionDefRaw_t* aExtensionDef);

	/* listextension */
	typedef void          (*PFN_LISTEXTENSION)   (PFN_RECEIVEEXTENSION aCallback);

	///----------------------------------------------------------------------------------------------------
	/// CArcApi Class
	/// 	Detects ArcDPS, whether the game, another proxy or Nexus loaded it, and calls its exports.
	///----------------------------------------------------------------------------------------------------
	class CArcApi
		: public Core::ILogChannel
		, public Engine::Graphics::IWindowNotifyHandler
		, public GW2::IAddonStateNotifyHandler
		, public IArcStateNotifier
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CArcApi(const Engine::CPaths* aPaths, const Engine::CLoader* aLoader);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CArcApi();

		///----------------------------------------------------------------------------------------------------
		/// IsInitialized:
		/// 	Returns true, if ArcDPS is loaded.
		///----------------------------------------------------------------------------------------------------
		bool IsInitialized();

		///----------------------------------------------------------------------------------------------------
		/// IsReady:
		/// 	Returns true, if ArcDPS is loaded and had time to load extensions itself.
		///----------------------------------------------------------------------------------------------------
		bool IsReady() const;

		///----------------------------------------------------------------------------------------------------
		/// GetArcIniPath:
		/// 	Returns the path of ArcDPS' .ini file.
		///----------------------------------------------------------------------------------------------------
		std::filesystem::path GetArcIniPath();

		///----------------------------------------------------------------------------------------------------
		/// LogToFile:
		/// 	Logs to ArcDPS' log file.
		///----------------------------------------------------------------------------------------------------
		void LogToFile(char* aMessage);

		///----------------------------------------------------------------------------------------------------
		/// LogToWindow:
		/// 	Logs to ArcDPS' log window.
		///----------------------------------------------------------------------------------------------------
		void LogToWindow(char* aMessage);

		///----------------------------------------------------------------------------------------------------
		/// GetColors:
		/// 	Returns the color arrays ArcDPS uses.
		///----------------------------------------------------------------------------------------------------
		ArcDPS::Colors_t GetColors();

		///----------------------------------------------------------------------------------------------------
		/// GetUIFlags:
		/// 	Returns ArcDPS' current UI settings.
		///----------------------------------------------------------------------------------------------------
		ArcDPS::UiFlags_t GetUIFlags();

		///----------------------------------------------------------------------------------------------------
		/// GetModifiers:
		/// 	Returns ArcDPS' current modifier keys.
		///----------------------------------------------------------------------------------------------------
		ArcDPS::Modifiers_t GetModifiers();

		///----------------------------------------------------------------------------------------------------
		/// AddEvent:
		/// 	Adds an event of the extension with the signature to ArcDPS' event processing.
		///----------------------------------------------------------------------------------------------------
		void AddEvent(ArcDPS::CombatEvent_t* aEvent, uint32_t aSignature);

		///----------------------------------------------------------------------------------------------------
		/// AddCombatEvent:
		/// 	Same as AddEvent, but the skill of the event is added to the skill table of the log.
		///----------------------------------------------------------------------------------------------------
		void AddCombatEvent(ArcDPS::CombatEvent_t* aEvent, uint32_t aSignature);

		///----------------------------------------------------------------------------------------------------
		/// AddExtension:
		/// 	Adds an extension to ArcDPS. Success, if ArcDPS already loaded the same module.
		/// 	Fills aOutExtension if the extension is loaded, whatever the result. Otherwise its signature is 0.
		/// 	Runs the init function of the extension.
		///----------------------------------------------------------------------------------------------------
		ArcDPS::EAddExtResult AddExtension(HMODULE aModule, ArcDPS::ExtensionDef_t& aOutExtension);

		///----------------------------------------------------------------------------------------------------
		/// RemoveExtension:
		/// 	Removes an extension from ArcDPS, which drops its reference on the module.
		/// 	Returns false, if the extension refused and is still loaded.
		///----------------------------------------------------------------------------------------------------
		bool RemoveExtension(uint32_t aSignature);

		///----------------------------------------------------------------------------------------------------
		/// GetExtensions:
		/// 	Returns a copy of the extensions ArcDPS loaded, from any directory. Nexus itself is left out.
		///----------------------------------------------------------------------------------------------------
		std::vector<ArcDPS::ExtensionDef_t> GetExtensions() const;

		///----------------------------------------------------------------------------------------------------
		/// ReceiveExtension:
		/// 	Extension receiver callback function for ListExtensions API call, see PollExtensions.
		///----------------------------------------------------------------------------------------------------
		void ReceiveExtension(ArcDPS::ExtensionDefRaw_t* aExtensionDef);

		///----------------------------------------------------------------------------------------------------
		/// OnWindowNotify:
		/// 	Detects an ArcDPS that was not loaded by Nexus, on the first window.
		///----------------------------------------------------------------------------------------------------
		void OnWindowNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// OnAddonStateNotify:
		/// 	Initializes when ArcDPS was loaded as a Nexus addon, releases it when it was unloaded.
		///----------------------------------------------------------------------------------------------------
		void OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature) override;

		private:
		struct FuncTable_t
		{
			ArcDPS::PFN_GETARCDPSINIPATH GetArcIniPath;
			ArcDPS::PFN_LOGFILE          LogToFile;
			ArcDPS::PFN_LOGWINDOW        LogToWindow;
			ArcDPS::PFN_GETCOLORS        GetColors;
			ArcDPS::PFN_GETUIFLAGS       GetUIFlags;
			ArcDPS::PFN_GETMODIFIERS     GetModifiers;
			ArcDPS::PFN_ADDEVENT         AddEvent;
			ArcDPS::PFN_ADDCOMBATEVENT   AddCombatEvent;
			ArcDPS::PFN_ADDEXTENSION2    AddExtension;
			ArcDPS::PFN_REMOVEEXTENSION2 RemoveExtension;
			ArcDPS::PFN_LISTEXTENSION    ListExtensions;
		};

		const Engine::CPaths*  Paths  = nullptr;
		const Engine::CLoader* Loader = nullptr;

		std::mutex        Mutex;                    /* Module is not released while extensions are added or removed. */
		HMODULE           Module           = nullptr;
		FuncTable_t       Functions        = {};
		bool              IsNexusAddon     = false; /* Module was loaded by the loader.       */
		bool              IsStartupChecked = false; /* Modules loaded by others were checked. */
		std::atomic<bool> HasScanned       = false; /* ArcDPS had time to load extensions.    */

		std::vector<ArcDPS::ExtensionDef_t> Polled; /* Filled by ReceiveExtension, guarded by Mutex. */

		mutable std::mutex                  ExtensionsMutex;
		std::vector<ArcDPS::ExtensionDef_t> Extensions;

		///----------------------------------------------------------------------------------------------------
		/// DetectExternal:
		/// 	Checks the paths other loaders load ArcDPS from: game proxy, chainload and Addon Loader.
		///----------------------------------------------------------------------------------------------------
		void DetectExternal();

		///----------------------------------------------------------------------------------------------------
		/// Initialize:
		/// 	Builds the function table, takes a reference on the module and queues RegisterBridge.
		/// 	Returns false, if the module is not ArcDPS or misses functions.
		///----------------------------------------------------------------------------------------------------
		bool Initialize(HMODULE aArcdpsModule);

		///----------------------------------------------------------------------------------------------------
		/// RegisterBridge:
		/// 	Adds Nexus as an extension to ArcDPS, unless ArcDPS found it in the game directory.
		/// 	Notifies that ArcDPS is ready.
		///----------------------------------------------------------------------------------------------------
		void RegisterBridge();

		///----------------------------------------------------------------------------------------------------
		/// PollExtensions:
		/// 	Updates which extensions are loaded and returns them. Mutex must be held.
		///----------------------------------------------------------------------------------------------------
		std::vector<ArcDPS::ExtensionDef_t> PollExtensions();

		///----------------------------------------------------------------------------------------------------
		/// Release:
		/// 	Clears the function table, drops the reference on the module and notifies that ArcDPS is unloaded.
		///----------------------------------------------------------------------------------------------------
		void Release();

		///----------------------------------------------------------------------------------------------------
		/// BuildFunctionTable:
		/// 	Builds the function table used to interface with ArcDPS.
		/// 	Returns true, if the function table was built.
		/// 	Returns false, if functions were missing from the provided module.
		///----------------------------------------------------------------------------------------------------
		bool BuildFunctionTable(HMODULE aArcdpsModule);
	};
}
