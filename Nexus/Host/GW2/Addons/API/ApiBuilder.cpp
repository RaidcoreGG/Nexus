///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ApiBuilder.cpp
/// Description  :  Contains the logic to map engine functions to the exposed API definitions.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ApiBuilder.h"

#include <assert.h>
#include <intrin.h>
#include <string>
#include <unordered_map>
#include <windows.h>

#include "ApiV1.h"
#include "ApiV2.h"
#include "ApiV3.h"
#include "ApiV4.h"
#include "ApiV5.h"
#include "ApiV6.h"
#include "Engine/DataLink/DlApi.h"
#include "Engine/Events/EvtApi.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Engine/Inputs/RawInput/RiApi.h"
#include "Engine/Inputs/RawInput/RiMessage.h"
#include "Core/Basics/Str.h"
#include "Core/Logging/LogApi.h"
#include "Host/GW2/ArcDPS/ArcApi.h"
#include "Host/GW2/Inputs/GameBinds/GbApi.h"
#include "UI/Services/Fonts/FontManager.h"
#include "UI/Services/Localization/LoclApi.h"
#include "UI/Services/EscapeClosing/EscapeClosing.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "UI/UiContext.h"
#include "UI/GW2/Components/HUD/Alerts/Alerts.h"
#include "UI/GW2/Components/HUD/QuickAccess/QuickAccess.h"
#include "UI/GW2/GameUi.h"
#include "UI/GW2/Components/HUD/Alerts/Alerts.h"
#include "UI/GW2/Components/HUD/QuickAccess/QuickAccess.h"
#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"
#include "Core/Platform/Windows/Exe/ExeGuard.h"

namespace Raidcore::GW2::API
{
	///----------------------------------------------------------------------------------------------------
	/// ToSpan:
	/// 	Wraps an addon provided buffer. A null pointer yields an empty span regardless of size.
	///----------------------------------------------------------------------------------------------------
	static std::span<const uint8_t> ToSpan(void* aData, size_t aSize)
	{
		if (!aData) { return {}; }

		return { static_cast<const uint8_t*>(aData), aSize };
	}

	static CApiContext* s_Api = nullptr;

	CApiContext::CApiContext(
		const Engine::CPaths*               aPaths,
		Engine::Graphics::RenderContext_t*  aRenderContext,
		Engine::CDataLinkApi*               aDataLinkApi,
		Engine::CEventApi*                  aEventApi,
		Engine::Input::CInputBindApi*       aInputBindApi,
		Engine::Input::CRawInputApi*        aRawInputApi,
		Engine::Graphics::CTextureLoader*   aTextureLoader,
		GW2::CGameBindsApi*                 aGameBindsApi,
		GW2::ArcDPS::CArcApi*               aArcApi,
		UI::CUiContext*                     aUiContext,
		GW2::CGameUi*                       aGameUi
	)
		: Paths(aPaths)
		, RenderContext(aRenderContext)
		, DataLinkApi(aDataLinkApi)
		, EventApi(aEventApi)
		, InputBindApi(aInputBindApi)
		, RawInputApi(aRawInputApi)
		, TextureLoader(aTextureLoader)
		, GameBindsApi(aGameBindsApi)
		, ArcApi(aArcApi)
		, UiContext(aUiContext)
		, FontManager(aUiContext->GetFontManager())
		, Localization(aUiContext->GetLocalization())
		, EscapeClosing(aUiContext->GetEscapeClosingService())
		, Alerts(aGameUi->GetAlerts())
		, QuickAccess(aGameUi->GetQuickAccess())
	{
		assert(!s_Api);
		s_Api = this;
	}

	CApiContext::~CApiContext()
	{
		s_Api = nullptr;
	}

	namespace DataLink
	{
		void* GetResource(const char* aIdentifier)
		{
			assert(s_Api);
			return s_Api->DataLinkApi->GetResource(aIdentifier);
		}

		void* ShareResource(const char* aIdentifier, size_t aResourceSize)
		{
			assert(s_Api);
			return s_Api->DataLinkApi->ShareResource(aIdentifier, aResourceSize, "", false);
		}
	}

	namespace Events
	{
		void Subscribe(const char* aIdentifier, Engine::EVENT_CONSUME aConsumeEventCallback)
		{
			assert(s_Api);
			s_Api->EventApi->Subscribe(aIdentifier, aConsumeEventCallback);

			// FIXME: Dirty hack to detect ArcDPS below. Do this cleaner later.
			if (s_Api->ArcApi->IsInitialized())
			{
				return;
			}

			if (!(strcmp("EV_ARCDPS_COMBATEVENT_LOCAL_RAW", aIdentifier) == 0 || strcmp("EV_ARCDPS_COMBATEVENT_SQUAD_RAW", aIdentifier) == 0))
			{
				return;
			}

			s_Api->ArcApi->TryDetect();
		}

		void Unsubscribe(const char* aIdentifier, Engine::EVENT_CONSUME aConsumeEventCallback)
		{
			assert(s_Api);
			s_Api->EventApi->Unsubscribe(aIdentifier, aConsumeEventCallback);
		}

		void RaiseEvent(const char* aIdentifier, void* aEventData)
		{
			assert(s_Api);
			s_Api->EventApi->Raise(aIdentifier, aEventData);
		}

		void RaiseNotification(const char* aIdentifier)
		{
			assert(s_Api);
			s_Api->EventApi->Raise(aIdentifier, nullptr);
		}

		void RaiseEventTargeted(uint32_t aSignature, const char* aIdentifier, void* aEventData)
		{
			assert(s_Api);
			s_Api->EventApi->Raise(aSignature, aIdentifier, aEventData);
		}

		void RaiseNotificationTargeted(uint32_t aSignature, const char* aIdentifier)
		{
			assert(s_Api);
			s_Api->EventApi->Raise(aSignature, aIdentifier, nullptr);
		}
	}

	namespace GameBinds
	{
		LRESULT SendWndProcToGame(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
		{
			assert(s_Api);
			return s_Api->GameBindsApi->SendWndProcToGame(hWnd, uMsg, wParam, lParam);
		}

		void PressAsync(EGameBinds aGameBind)
		{
			assert(s_Api);
			s_Api->GameBindsApi->PressAsync(aGameBind);
		}

		void ReleaseAsync(EGameBinds aGameBind)
		{
			assert(s_Api);
			s_Api->GameBindsApi->ReleaseAsync(aGameBind);
		}

		void InvokeAsync(EGameBinds aGameBind, int aDuration)
		{
			assert(s_Api);
			s_Api->GameBindsApi->InvokeAsync(aGameBind, aDuration);
		}

		void Press(EGameBinds aGameBind)
		{
			assert(s_Api);
			s_Api->GameBindsApi->Press(aGameBind);
		}

		void Release(EGameBinds aGameBind)
		{
			assert(s_Api);
			s_Api->GameBindsApi->Release(aGameBind);
		}

		bool IsBound(EGameBinds aGameBind)
		{
			assert(s_Api);
			return s_Api->GameBindsApi->IsBound(aGameBind);
		}
	}

	namespace Paths
	{
		const char* GetGameDirectory()
		{
			assert(s_Api);
			static const std::string s_GameDir = s_Api->Paths->GetRootDirectory().string();
			return s_GameDir.c_str();
		}

		const char* GetAddonDirectory(const char* aName)
		{
			assert(s_Api);
			static const std::string s_AddonsDir = s_Api->Paths->GetAddonsDirectory().string();

			if (aName == nullptr || strcmp(aName, "") == 0)
			{
				return s_AddonsDir.c_str();
			}
			else
			{
				static std::mutex               s_Mutex{};
				static std::vector<std::string> s_Paths{};

				std::filesystem::path path = s_Api->Paths->GetAddonsDirectory() / aName;

				const std::lock_guard<std::mutex> lock(s_Mutex);

				auto it = std::find(s_Paths.begin(), s_Paths.end(), path.string());

				if (it == s_Paths.end())
				{
					s_Paths.push_back(path.string());
					it = s_Paths.end() - 1;
				}

				return it->c_str();
			}
		}

		const char* GetCommonDirectory()
		{
			assert(s_Api);
			static const std::string s_CommonDir = s_Api->Paths->GetCommonDirectory().string();
			return s_CommonDir.c_str();
		}
	}

	namespace InputBinds
	{
		///----------------------------------------------------------------------------------------------------
		/// FromString:
		/// 	Parses the string representation of the legacy ABI (e.g. "ALT+SHIFT+T") into a Bind_t.
		///----------------------------------------------------------------------------------------------------
		static Engine::Input::Bind_t FromString(std::string aInputBind)
		{
			using namespace Engine::Input;

			Bind_t ib{};

			if (Core::Str::ToLower(aInputBind) == "(null)") { return ib; }

			aInputBind = Core::Str::ToUpper(aInputBind);
			std::string delimiter = "+";

			size_t pos = 0;
			std::string token;
			while ((pos = aInputBind.find(delimiter)) != std::string::npos)
			{
				token = aInputBind.substr(0, pos);
				aInputBind.erase(0, pos + delimiter.length());

				if (token == "ALT")
				{
					ib.Modifiers |= EModifiers::Alt;
				}
				else if (token == "CTRL")
				{
					ib.Modifiers |= EModifiers::Ctrl;
				}
				else if (token == "SHIFT")
				{
					ib.Modifiers |= EModifiers::Shift;
				}
			}

			if (aInputBind == "LMB")
			{
				ib.Device = EDevice::Mouse;
				ib.Code = (unsigned short)EMouseButtons::LMB;
			}
			else if (aInputBind == "RMB")
			{
				ib.Device = EDevice::Mouse;
				ib.Code = (unsigned short)EMouseButtons::RMB;
			}
			else if (aInputBind == "MMB")
			{
				ib.Device = EDevice::Mouse;
				ib.Code = (unsigned short)EMouseButtons::MMB;
			}
			else if (aInputBind == "M4")
			{
				ib.Device = EDevice::Mouse;
				ib.Code = (unsigned short)EMouseButtons::M4;
			}
			else if (aInputBind == "M5")
			{
				ib.Device = EDevice::Mouse;
				ib.Code = (unsigned short)EMouseButtons::M5;
			}
			else
			{
				ib.Device = EDevice::Keyboard;

				static std::unordered_map<std::string, unsigned short> s_ScancodeLUT;
				static bool s_IsLUTBuilt = []
				{
					for (long long i = 0; i <= 255; i++)
					{
						/* create key msg lparam */
						KeystrokeMessageFlags key{};
						key.ScanCode = i;

						/* get the scancode (current i) */
						{
							char buff[256]{};
							GetKeyNameTextA(static_cast<LONG>(KMFToLParam(key)), buff, sizeof(buff));
							s_ScancodeLUT.emplace(buff, key.GetScanCode());
						}

						key.ExtendedFlag = 1;

						/* get the scancode again, but this time with the extended flag */
						{
							char buff[256]{};
							GetKeyNameTextA(static_cast<LONG>(KMFToLParam(key)), buff, sizeof(buff));
							s_ScancodeLUT.emplace(buff, key.GetScanCode());
						}
					};
					return true;
				}();

				auto it = s_ScancodeLUT.find(aInputBind);

				if (it != s_ScancodeLUT.end())
				{
					ib.Code = it->second;
				}
			}

			return ib;
		}

		void RegisterWithString(const char* aIdentifier, Engine::Input::IB_CALLBACK_V1 aInputBindHandler, const char* aInputBind)
		{
			assert(s_Api);
			s_Api->InputBindApi->Register(aIdentifier, Engine::Input::EIbHandlerType::DownAsync, aInputBindHandler, FromString(aInputBind));
		}

		void RegisterWithStruct(const char* aIdentifier, Engine::Input::IB_CALLBACK_V1 aInputBindHandler, InputBindV1_t aInputBind)
		{
			assert(s_Api);
			s_Api->InputBindApi->Register(
				aIdentifier,
				Engine::Input::EIbHandlerType::DownAsync,
				aInputBindHandler,
				Engine::Input::Bind_t{
					aInputBind.Alt,
					aInputBind.Ctrl,
					aInputBind.Shift,
					Engine::Input::EDevice::Keyboard,
					aInputBind.Key
				}
			);
		}

		void RegisterWithString2(const char* aIdentifier, Engine::Input::IB_CALLBACK_V2 aInputBindHandler, const char* aInputBind)
		{
			assert(s_Api);
			s_Api->InputBindApi->Register(aIdentifier, Engine::Input::EIbHandlerType::DownReleaseAsync, aInputBindHandler, FromString(aInputBind));
		}

		void RegisterWithStruct2(const char* aIdentifier, Engine::Input::IB_CALLBACK_V2 aInputBindHandler, InputBindV1_t aInputBind)
		{
			assert(s_Api);
			s_Api->InputBindApi->Register(
				aIdentifier,
				Engine::Input::EIbHandlerType::DownReleaseAsync,
				aInputBindHandler,
				Engine::Input::Bind_t{
					aInputBind.Alt,
					aInputBind.Ctrl,
					aInputBind.Shift,
					Engine::Input::EDevice::Keyboard,
					aInputBind.Key
				}
			);
		}

		void InvokeInputBind(const char* aIdentifier, bool aIsRelease)
		{
			assert(s_Api);
			s_Api->InputBindApi->Invoke(aIdentifier, aIsRelease);
		}

		void Deregister(const char* aIdentifier)
		{
			assert(s_Api);
			s_Api->InputBindApi->Deregister(aIdentifier);
		}
	}

	namespace RawInput
	{
		void Register(Engine::Input::WNDPROC_CALLBACK aWndProcCallback)
		{
			assert(s_Api);
			s_Api->RawInputApi->Register(aWndProcCallback);
		}

		void Deregister(Engine::Input::WNDPROC_CALLBACK aWndProcCallback)
		{
			assert(s_Api);
			s_Api->RawInputApi->Deregister(aWndProcCallback);
		}
	}

	namespace Localization
	{
		const char* Translate(const char* aIdentifier)
		{
			assert(s_Api);
			return s_Api->Localization->Translate(aIdentifier);
		}

		const char* TranslateTo(const char* aIdentifier, const char* aLanguageIdentifier)
		{
			assert(s_Api);
			return s_Api->Localization->Translate(aIdentifier, aLanguageIdentifier);
		}

		/* Not inlined: the return address must be the addon's call site, so the text is removed when it unloads. */
		__declspec(noinline) void Set(const char* aIdentifier, const char* aLanguageIdentifier, const char* aString)
		{
			assert(s_Api);
			s_Api->Localization->Set(aIdentifier, aLanguageIdentifier, aString, _ReturnAddress());
		}
	}

	namespace Logger
	{
		void LogMessage(Core::ELogLevel aLogLevel, const char* aStr)
		{
			Core::CLogApi::Get()->LogUnformatted(aLogLevel, "Addon", aStr);
		}

		void LogMessage2(Core::ELogLevel aLogLevel, const char* aChannel, const char* aStr)
		{
			Core::CLogApi::Get()->LogUnformatted(aLogLevel, aChannel, aStr);
		}
	}

	namespace TextureLoader
	{
		Engine::Graphics::Texture_t* Get(const char* aIdentifier)
		{
			assert(s_Api);
			return s_Api->TextureLoader->Get(aIdentifier);
		}

		Engine::Graphics::Texture_t* GetOrCreateFromFile(const char* aIdentifier, const char* aFilename)
		{
			assert(s_Api);
			return s_Api->TextureLoader->GetOrCreate(aIdentifier, aFilename);
		}

		Engine::Graphics::Texture_t* GetOrCreateFromResource(const char* aIdentifier, unsigned aResourceID, HMODULE aModule)
		{
			assert(s_Api);
			return s_Api->TextureLoader->GetOrCreate(aIdentifier, aResourceID, "PNG", aModule);
		}

		Engine::Graphics::Texture_t* GetOrCreateFromURL(const char* aIdentifier, const char* aRemote, const char* aEndpoint)
		{
			assert(s_Api);
			return s_Api->TextureLoader->GetOrCreate(aIdentifier, aRemote, aEndpoint);
		}

		Engine::Graphics::Texture_t* GetOrCreateFromMemory(const char* aIdentifier, void* aData, size_t aSize)
		{
			assert(s_Api);
			return s_Api->TextureLoader->GetOrCreate(aIdentifier, ToSpan(aData, aSize));
		}

		void LoadFromFile(const char* aIdentifier, const char* aFilename, Engine::Graphics::TEXTURES_RECEIVECALLBACK aCallback)
		{
			assert(s_Api);
			s_Api->TextureLoader->Load(aIdentifier, aFilename, aCallback, true);
		}

		void LoadFromResource(const char* aIdentifier, unsigned aResourceID, HMODULE aModule, Engine::Graphics::TEXTURES_RECEIVECALLBACK aCallback)
		{
			assert(s_Api);
			s_Api->TextureLoader->Load(aIdentifier, aResourceID, "PNG", aModule, aCallback, true);
		}

		void LoadFromURL(const char* aIdentifier, const char* aRemote, const char* aEndpoint, Engine::Graphics::TEXTURES_RECEIVECALLBACK aCallback)
		{
			assert(s_Api);
			s_Api->TextureLoader->Load(aIdentifier, aRemote, aEndpoint, aCallback, true);
		}

		void LoadFromMemory(const char* aIdentifier, void* aData, size_t aSize, Engine::Graphics::TEXTURES_RECEIVECALLBACK aCallback)
		{
			assert(s_Api);
			s_Api->TextureLoader->Load(aIdentifier, ToSpan(aData, aSize), aCallback, true);
		}
	}

	namespace Updater
	{
		void RequestUpdate(signed int aSignature, const char* aUpdateURL)
		{
			// FIXME: self updating
			/*assert(s_Updater);
			assert(s_Loader);

			if (!aSignature) { return; }
			if (!aUpdateURL) { return; }

			const std::lock_guard<std::mutex> lock(s_Loader->Mutex);

			Addon_t* addon = s_Loader->FindAddonBySig(aSignature);

			if (!addon) { return; }
			if (!addon->Definitions) { return; }
			if (addon->Definitions->Provider != EUpdateProvider::Self)
			{
				LogWarning(CH_UPDATER, "Update requested for %s but provider is not EUpdateProvider::Self. Cancelling.", addon->Definitions->Name);
				return;
			}

			std::filesystem::path path = addon->Path;

			AddonInfo_t addonInfo
			{
				addon->Definitions->Signature,
				addon->Definitions->Name,
				addon->Definitions->Version,
				addon->Definitions->Provider,
				aUpdateURL,
				addon->MD5
			};

			std::thread([path, addonInfo]()
			{
				s_Updater->UpdateAddon(path, addonInfo);
			}).detach();*/
		}
	}

	namespace UIRoot::GUI
	{
		void Register(UI::ERenderType aRenderType, UI::GUI_RENDER aRenderCallback)
		{
			assert(s_Api);
			s_Api->UiContext->GetRenderMgr()->Register(aRenderType, aRenderCallback);
		}

		void Deregister(UI::GUI_RENDER aRenderCallback)
		{
			assert(s_Api);
			s_Api->UiContext->GetRenderMgr()->Deregister(aRenderCallback);
		}
	}

	namespace UIRoot::Fonts
	{
		void Get(const char* aIdentifier, UI::FONTS_RECEIVECALLBACK aCallback)
		{
			assert(s_Api);

			if (!aCallback) { return; }

			UI::ManagedFont_t* font = s_Api->FontManager->Get(aIdentifier);

			PROFILE_SCOPE("Fonts/" + Raidcore::Engine::Diagnostics::GetModuleName(aCallback));

			if (font)
			{
				font->Subscribers.push_back(aCallback);
				Core::Windows::Fault_t fault{};
				if (!Core::Windows::Guard([&] { aCallback(aIdentifier, font->Pointer); }, &fault))
				{
					Core::LogCritical(s_Api->FontManager->GetLogChannel(), "Font callback of %s crashed. (%s) %s", Engine::Diagnostics::GetModuleName(aCallback).c_str(), aIdentifier, Core::Windows::ToString(fault).c_str());
				}
			}
			else
			{
				Core::Windows::Fault_t fault{};
				if (!Core::Windows::Guard([&] { aCallback(aIdentifier, nullptr); }, &fault))
				{
					Core::LogCritical(s_Api->FontManager->GetLogChannel(), "Font callback of %s crashed. (%s) %s", Engine::Diagnostics::GetModuleName(aCallback).c_str(), aIdentifier, Core::Windows::ToString(fault).c_str());
				}
			}
		}

		void Release(const char* aIdentifier, UI::FONTS_RECEIVECALLBACK aCallback)
		{
			assert(s_Api);

			if (!aCallback) { return; }

			s_Api->FontManager->Release(aIdentifier, aCallback);
		}

		void AddFontFromFile(const char* aIdentifier, float aFontSize, const char* aFilename, UI::FONTS_RECEIVECALLBACK aCallback, ImFontConfig* aConfig)
		{
			assert(s_Api);

			s_Api->FontManager->AddFont(aIdentifier, aFontSize, aFilename, aCallback, aConfig);
		}

		void AddFontFromResource(const char* aIdentifier, float aFontSize, unsigned aResourceID, HMODULE aModule, UI::FONTS_RECEIVECALLBACK aCallback, ImFontConfig* aConfig)
		{
			assert(s_Api);

			s_Api->FontManager->AddFont(aIdentifier, aFontSize, aResourceID, RT_FONT, aModule, aCallback, aConfig);
		}

		void AddFontFromMemory(const char* aIdentifier, float aFontSize, void* aData, size_t aSize, UI::FONTS_RECEIVECALLBACK aCallback, ImFontConfig* aConfig)
		{
			assert(s_Api);

			s_Api->FontManager->AddFont(aIdentifier, aFontSize, ToSpan(aData, aSize), aCallback, aConfig);
		}

		void ResizeFont(const char* aIdentifier, float aFontSize)
		{
			assert(s_Api);

			s_Api->FontManager->ResizeFont(aIdentifier, aFontSize);
		}
	}

	namespace UIRoot::Alerts
	{
		void Notify(const char* aMessage)
		{
			assert(s_Api);
			s_Api->Alerts->Notify(UI::EAlertType::Info, aMessage);
		}
	}

	namespace UIRoot::QuickAccess
	{
		/* The identifier of the Nexus shortcut on older versions, which addons still use. */
		static const char* ResolveShortcutID(const char* aIdentifier)
		{
			return aIdentifier && strcmp(aIdentifier, "0_QA_MENU") == 0 ? UI::QA_MENU : aIdentifier;
		}

		void AddShortcut(const char* aIdentifier, const char* aTextureIdentifier, const char* aTextureHoverIdentifier, const char* aInputBindIdentifier, const char* aTooltipText)
		{
			assert(s_Api);
			s_Api->QuickAccess->AddShortcut(ResolveShortcutID(aIdentifier), aTextureIdentifier, aTextureHoverIdentifier, aInputBindIdentifier, aTooltipText);
		}

		void RemoveShortcut(const char* aIdentifier)
		{
			assert(s_Api);
			s_Api->QuickAccess->RemoveShortcut(ResolveShortcutID(aIdentifier));
		}

		void PushNotification(const char* aIdentifier)
		{
			assert(s_Api);
			s_Api->QuickAccess->PushNotification(ResolveShortcutID(aIdentifier), "Generic");
		}

		void SetNotificationShortcut(const char* aIdentifier, bool aState)
		{
			assert(s_Api);

			if (aState)
			{
				s_Api->QuickAccess->PushNotification(ResolveShortcutID(aIdentifier), "Generic");
			}
			else
			{
				s_Api->QuickAccess->PopNotification(ResolveShortcutID(aIdentifier), "Generic");
			}
		}

		void AddContextItem(const char* aIdentifier, UI::GUI_RENDER aShortcutRenderCallback)
		{
			assert(s_Api);
			s_Api->QuickAccess->AddContextItem(aIdentifier, aShortcutRenderCallback);
		}

		void AddContextItem2(const char* aIdentifier, const char* aTargetShortcutIdentifier, UI::GUI_RENDER aShortcutRenderCallback)
		{
			assert(s_Api);
			s_Api->QuickAccess->AddContextItem(aIdentifier, aTargetShortcutIdentifier ? ResolveShortcutID(aTargetShortcutIdentifier) : UI::QA_MENU, aShortcutRenderCallback);
		}

		void RemoveContextItem(const char* aIdentifier)
		{
			assert(s_Api);
			s_Api->QuickAccess->RemoveContextItem(aIdentifier);
		}
	}

	namespace UIRoot::EscapeClosing
	{
		void Register(const char* aWindowName, bool* aIsVisible)
		{
			assert(s_Api);
			s_Api->EscapeClosing->Register(aWindowName, aIsVisible);
		}

		void Deregister(const char* aWindowName)
		{
			assert(s_Api);
			s_Api->EscapeClosing->Deregister(aWindowName);
		}
	}

	AddonAPI_t* Get(uint32_t aVersion, bool aSetImGuiContext)
	{
		assert(s_Api);

		/* Create the requested version/configuration and return it. */
		switch (aVersion)
		{
			case 1:
			{
				AddonAPI1_t* api = new AddonAPI1_t();
				
				api->SwapChain = s_Api->RenderContext->SwapChain;
				api->ImguiContext = aSetImGuiContext ? ImGui::GetCurrentContext() : nullptr;
				api->ImguiMalloc = aSetImGuiContext ? ImGui::MemAlloc : nullptr;
				api->ImguiFree = aSetImGuiContext ? ImGui::MemFree : nullptr;
				api->RegisterRender = UIRoot::GUI::Register;
				api->DeregisterRender = UIRoot::GUI::Deregister;

				api->GetGameDirectory = Paths::GetGameDirectory;
				api->GetAddonDirectory = Paths::GetAddonDirectory;
				api->GetCommonDirectory = Paths::GetCommonDirectory;

				api->CreateHook = MH_CreateHook;
				api->RemoveHook = MH_RemoveHook;
				api->EnableHook = MH_EnableHook;
				api->DisableHook = MH_DisableHook;

				api->Log = Logger::LogMessage;

				api->RaiseEvent = Events::RaiseEvent;
				api->SubscribeEvent = Events::Subscribe;
				api->UnsubscribeEvent = Events::Unsubscribe;

				api->RegisterWndProc = RawInput::Register;
				api->DeregisterWndProc = RawInput::Deregister;

				api->RegisterInputBindWithString = InputBinds::RegisterWithString;
				api->RegisterInputBindWithStruct = InputBinds::RegisterWithStruct;
				api->DeregisterInputBind = InputBinds::Deregister;

				api->GetResource = DataLink::GetResource;
				api->ShareResource = DataLink::ShareResource;

				api->GetTexture = TextureLoader::Get;
				api->LoadTextureFromFile = TextureLoader::LoadFromFile;
				api->LoadTextureFromResource = TextureLoader::LoadFromResource;
				api->LoadTextureFromURL = TextureLoader::LoadFromURL;

				api->AddShortcut = UIRoot::QuickAccess::AddShortcut;
				api->RemoveShortcut = UIRoot::QuickAccess::RemoveShortcut;
				api->AddSimpleShortcut = UIRoot::QuickAccess::AddContextItem;
				api->RemoveSimpleShortcut = UIRoot::QuickAccess::RemoveContextItem;

				return api;
			}
			case 2:
			{
				AddonAPI2_t* api = new AddonAPI2_t();

				api->SwapChain = s_Api->RenderContext->SwapChain;
				api->ImguiContext = aSetImGuiContext ? ImGui::GetCurrentContext() : nullptr;
				api->ImguiMalloc = aSetImGuiContext ? ImGui::MemAlloc : nullptr;
				api->ImguiFree = aSetImGuiContext ? ImGui::MemFree : nullptr;
				api->RegisterRender = UIRoot::GUI::Register;
				api->DeregisterRender = UIRoot::GUI::Deregister;

				api->GetGameDirectory = Paths::GetGameDirectory;
				api->GetAddonDirectory = Paths::GetAddonDirectory;
				api->GetCommonDirectory = Paths::GetCommonDirectory;

				api->CreateHook = MH_CreateHook;
				api->RemoveHook = MH_RemoveHook;
				api->EnableHook = MH_EnableHook;
				api->DisableHook = MH_DisableHook;

				api->Log = Logger::LogMessage2;

				api->RaiseEvent = Events::RaiseEvent;
				api->RaiseEventNotification = Events::RaiseNotification;
				api->SubscribeEvent = Events::Subscribe;
				api->UnsubscribeEvent = Events::Unsubscribe;

				api->RegisterWndProc = RawInput::Register;
				api->DeregisterWndProc = RawInput::Deregister;
				api->SendWndProcToGameOnly = GameBinds::SendWndProcToGame;

				api->RegisterInputBindWithString = InputBinds::RegisterWithString;
				api->RegisterInputBindWithStruct = InputBinds::RegisterWithStruct;
				api->DeregisterInputBind = InputBinds::Deregister;

				api->GetResource = DataLink::GetResource;
				api->ShareResource = DataLink::ShareResource;

				api->GetTexture = TextureLoader::Get;
				api->GetTextureOrCreateFromFile = TextureLoader::GetOrCreateFromFile;
				api->GetTextureOrCreateFromResource = TextureLoader::GetOrCreateFromResource;
				api->GetTextureOrCreateFromURL = TextureLoader::GetOrCreateFromURL;
				api->GetTextureOrCreateFromMemory = TextureLoader::GetOrCreateFromMemory;
				api->LoadTextureFromFile = TextureLoader::LoadFromFile;
				api->LoadTextureFromResource = TextureLoader::LoadFromResource;
				api->LoadTextureFromURL = TextureLoader::LoadFromURL;
				api->LoadTextureFromMemory = TextureLoader::LoadFromMemory;

				api->AddShortcut = UIRoot::QuickAccess::AddShortcut;
				api->RemoveShortcut = UIRoot::QuickAccess::RemoveShortcut;
				api->PushNotification = UIRoot::QuickAccess::PushNotification;
				api->AddSimpleShortcut = UIRoot::QuickAccess::AddContextItem;
				api->RemoveSimpleShortcut = UIRoot::QuickAccess::RemoveContextItem;

				api->Translate = Localization::Translate;
				api->TranslateTo = Localization::TranslateTo;

				return api;
			}
			case 3:
			{
				AddonAPI3_t* api = new AddonAPI3_t();

				api->SwapChain = s_Api->RenderContext->SwapChain;
				api->ImguiContext = aSetImGuiContext ? ImGui::GetCurrentContext() : nullptr;
				api->ImguiMalloc = aSetImGuiContext ? ImGui::MemAlloc : nullptr;
				api->ImguiFree = aSetImGuiContext ? ImGui::MemFree : nullptr;
				api->RegisterRender = UIRoot::GUI::Register;
				api->DeregisterRender = UIRoot::GUI::Deregister;

				api->GetGameDirectory = Paths::GetGameDirectory;
				api->GetAddonDirectory = Paths::GetAddonDirectory;
				api->GetCommonDirectory = Paths::GetCommonDirectory;

				api->CreateHook = MH_CreateHook;
				api->RemoveHook = MH_RemoveHook;
				api->EnableHook = MH_EnableHook;
				api->DisableHook = MH_DisableHook;

				api->Log = Logger::LogMessage2;

				api->SendAlert = UIRoot::Alerts::Notify;

				api->RaiseEvent = Events::RaiseEvent;
				api->RaiseEventNotification = Events::RaiseNotification;
				api->RaiseEventTargeted = Events::RaiseEventTargeted;
				api->RaiseEventNotificationTargeted = Events::RaiseNotificationTargeted;
				api->SubscribeEvent = Events::Subscribe;
				api->UnsubscribeEvent = Events::Unsubscribe;

				api->RegisterWndProc = RawInput::Register;
				api->DeregisterWndProc = RawInput::Deregister;
				api->SendWndProcToGameOnly = GameBinds::SendWndProcToGame;

				api->RegisterInputBindWithString = InputBinds::RegisterWithString;
				api->RegisterInputBindWithStruct = InputBinds::RegisterWithStruct;
				api->DeregisterInputBind = InputBinds::Deregister;

				api->GetResource = DataLink::GetResource;
				api->ShareResource = DataLink::ShareResource;

				api->GetTexture = TextureLoader::Get;
				api->GetTextureOrCreateFromFile = TextureLoader::GetOrCreateFromFile;
				api->GetTextureOrCreateFromResource = TextureLoader::GetOrCreateFromResource;
				api->GetTextureOrCreateFromURL = TextureLoader::GetOrCreateFromURL;
				api->GetTextureOrCreateFromMemory = TextureLoader::GetOrCreateFromMemory;
				api->LoadTextureFromFile = TextureLoader::LoadFromFile;
				api->LoadTextureFromResource = TextureLoader::LoadFromResource;
				api->LoadTextureFromURL = TextureLoader::LoadFromURL;
				api->LoadTextureFromMemory = TextureLoader::LoadFromMemory;

				api->AddShortcut = UIRoot::QuickAccess::AddShortcut;
				api->RemoveShortcut = UIRoot::QuickAccess::RemoveShortcut;
				api->PushNotification = UIRoot::QuickAccess::PushNotification;
				api->AddSimpleShortcut = UIRoot::QuickAccess::AddContextItem;
				api->RemoveSimpleShortcut = UIRoot::QuickAccess::RemoveContextItem;

				api->Translate = Localization::Translate;
				api->TranslateTo = Localization::TranslateTo;

				return api;
			}
			case 4:
			{
				AddonAPI4_t* api = new AddonAPI4_t();

				api->SwapChain = s_Api->RenderContext->SwapChain;
				api->ImguiContext = aSetImGuiContext ? ImGui::GetCurrentContext() : nullptr;
				api->ImguiMalloc = aSetImGuiContext ? ImGui::MemAlloc : nullptr;
				api->ImguiFree = aSetImGuiContext ? ImGui::MemFree : nullptr;
				api->RegisterRender = UIRoot::GUI::Register;
				api->DeregisterRender = UIRoot::GUI::Deregister;

				api->RequestUpdate = Updater::RequestUpdate;

				api->GetGameDirectory = Paths::GetGameDirectory;
				api->GetAddonDirectory = Paths::GetAddonDirectory;
				api->GetCommonDirectory = Paths::GetCommonDirectory;

				api->CreateHook = MH_CreateHook;
				api->RemoveHook = MH_RemoveHook;
				api->EnableHook = MH_EnableHook;
				api->DisableHook = MH_DisableHook;

				api->Log = Logger::LogMessage2;

				api->SendAlert = UIRoot::Alerts::Notify;

				api->RaiseEvent = Events::RaiseEvent;
				api->RaiseEventNotification = Events::RaiseNotification;
				api->RaiseEventTargeted = Events::RaiseEventTargeted;
				api->RaiseEventNotificationTargeted = Events::RaiseNotificationTargeted;
				api->SubscribeEvent = Events::Subscribe;
				api->UnsubscribeEvent = Events::Unsubscribe;

				api->RegisterWndProc = RawInput::Register;
				api->DeregisterWndProc = RawInput::Deregister;
				api->SendWndProcToGameOnly = GameBinds::SendWndProcToGame;

				api->RegisterInputBindWithString = InputBinds::RegisterWithString2;
				api->RegisterInputBindWithStruct = InputBinds::RegisterWithStruct2;
				api->DeregisterInputBind = InputBinds::Deregister;

				api->GetResource = DataLink::GetResource;
				api->ShareResource = DataLink::ShareResource;

				api->GetTexture = TextureLoader::Get;
				api->GetTextureOrCreateFromFile = TextureLoader::GetOrCreateFromFile;
				api->GetTextureOrCreateFromResource = TextureLoader::GetOrCreateFromResource;
				api->GetTextureOrCreateFromURL = TextureLoader::GetOrCreateFromURL;
				api->GetTextureOrCreateFromMemory = TextureLoader::GetOrCreateFromMemory;
				api->LoadTextureFromFile = TextureLoader::LoadFromFile;
				api->LoadTextureFromResource = TextureLoader::LoadFromResource;
				api->LoadTextureFromURL = TextureLoader::LoadFromURL;
				api->LoadTextureFromMemory = TextureLoader::LoadFromMemory;

				api->AddShortcut = UIRoot::QuickAccess::AddShortcut;
				api->RemoveShortcut = UIRoot::QuickAccess::RemoveShortcut;
				api->PushNotification = UIRoot::QuickAccess::PushNotification;
				api->AddSimpleShortcut = UIRoot::QuickAccess::AddContextItem;
				api->RemoveSimpleShortcut = UIRoot::QuickAccess::RemoveContextItem;

				api->Translate = Localization::Translate;
				api->TranslateTo = Localization::TranslateTo;

				api->GetFont = UIRoot::Fonts::Get;
				api->ReleaseFont = UIRoot::Fonts::Release;
				api->AddFontFromFile = UIRoot::Fonts::AddFontFromFile;
				api->AddFontFromResource = UIRoot::Fonts::AddFontFromResource;
				api->AddFontFromMemory = UIRoot::Fonts::AddFontFromMemory;

				return api;
			}
			case 5:
			{
				AddonAPI5_t* api = new AddonAPI5_t();

				api->SwapChain = s_Api->RenderContext->SwapChain;
				api->ImguiContext = aSetImGuiContext ? ImGui::GetCurrentContext() : nullptr;
				api->ImguiMalloc = aSetImGuiContext ? ImGui::MemAlloc : nullptr;
				api->ImguiFree = aSetImGuiContext ? ImGui::MemFree : nullptr;
				api->RegisterRender = UIRoot::GUI::Register;
				api->DeregisterRender = UIRoot::GUI::Deregister;

				api->RequestUpdate = Updater::RequestUpdate;

				api->GetGameDirectory = Paths::GetGameDirectory;
				api->GetAddonDirectory = Paths::GetAddonDirectory;
				api->GetCommonDirectory = Paths::GetCommonDirectory;

				api->CreateHook = MH_CreateHook;
				api->RemoveHook = MH_RemoveHook;
				api->EnableHook = MH_EnableHook;
				api->DisableHook = MH_DisableHook;

				api->Log = Logger::LogMessage2;

				api->SendAlert = UIRoot::Alerts::Notify;

				api->RaiseEvent = Events::RaiseEvent;
				api->RaiseEventNotification = Events::RaiseNotification;
				api->RaiseEventTargeted = Events::RaiseEventTargeted;
				api->RaiseEventNotificationTargeted = Events::RaiseNotificationTargeted;
				api->SubscribeEvent = Events::Subscribe;
				api->UnsubscribeEvent = Events::Unsubscribe;

				api->RegisterWndProc = RawInput::Register;
				api->DeregisterWndProc = RawInput::Deregister;
				api->SendWndProcToGameOnly = GameBinds::SendWndProcToGame;

				api->InvokeInputBind = InputBinds::InvokeInputBind;
				api->RegisterInputBindWithString = InputBinds::RegisterWithString2;
				api->RegisterInputBindWithStruct = InputBinds::RegisterWithStruct2;
				api->DeregisterInputBind = InputBinds::Deregister;

				api->GetResource = DataLink::GetResource;
				api->ShareResource = DataLink::ShareResource;

				api->GetTexture = TextureLoader::Get;
				api->GetTextureOrCreateFromFile = TextureLoader::GetOrCreateFromFile;
				api->GetTextureOrCreateFromResource = TextureLoader::GetOrCreateFromResource;
				api->GetTextureOrCreateFromURL = TextureLoader::GetOrCreateFromURL;
				api->GetTextureOrCreateFromMemory = TextureLoader::GetOrCreateFromMemory;
				api->LoadTextureFromFile = TextureLoader::LoadFromFile;
				api->LoadTextureFromResource = TextureLoader::LoadFromResource;
				api->LoadTextureFromURL = TextureLoader::LoadFromURL;
				api->LoadTextureFromMemory = TextureLoader::LoadFromMemory;

				api->AddShortcut = UIRoot::QuickAccess::AddShortcut;
				api->RemoveShortcut = UIRoot::QuickAccess::RemoveShortcut;
				api->PushNotification = UIRoot::QuickAccess::PushNotification;
				api->AddSimpleShortcut = UIRoot::QuickAccess::AddContextItem;
				api->RemoveSimpleShortcut = UIRoot::QuickAccess::RemoveContextItem;

				api->Translate = Localization::Translate;
				api->TranslateTo = Localization::TranslateTo;
				api->SetTranslatedString = Localization::Set;

				api->GetFont = UIRoot::Fonts::Get;
				api->ReleaseFont = UIRoot::Fonts::Release;
				api->AddFontFromFile = UIRoot::Fonts::AddFontFromFile;
				api->AddFontFromResource = UIRoot::Fonts::AddFontFromResource;
				api->AddFontFromMemory = UIRoot::Fonts::AddFontFromMemory;

				return api;
			}
			case 6:
			{
				AddonAPI6_t* api = new AddonAPI6_t();

				api->SwapChain = s_Api->RenderContext->SwapChain;
				api->ImguiContext = aSetImGuiContext ? ImGui::GetCurrentContext() : nullptr;
				api->ImguiMalloc = aSetImGuiContext ? ImGui::MemAlloc : nullptr;
				api->ImguiFree = aSetImGuiContext ? ImGui::MemFree : nullptr;

				api->Renderer.Register = UIRoot::GUI::Register;
				api->Renderer.Deregister = UIRoot::GUI::Deregister;

				api->RequestUpdate = Updater::RequestUpdate;

				api->Log = Logger::LogMessage2;

				api->UI.SendAlert = UIRoot::Alerts::Notify;
				api->UI.RegisterCloseOnEscape = UIRoot::EscapeClosing::Register;
				api->UI.DeregisterCloseOnEscape = UIRoot::EscapeClosing::Deregister;

				api->Paths.GetGameDirectory = Paths::GetGameDirectory;
				api->Paths.GetAddonDirectory = Paths::GetAddonDirectory;
				api->Paths.GetCommonDirectory = Paths::GetCommonDirectory;

				api->MinHook.Create = MH_CreateHook;
				api->MinHook.Remove = MH_RemoveHook;
				api->MinHook.Enable = MH_EnableHook;
				api->MinHook.Disable = MH_DisableHook;

				api->Events.Raise = Events::RaiseEvent;
				api->Events.RaiseNotification = Events::RaiseNotification;
				api->Events.RaiseTargeted = Events::RaiseEventTargeted;
				api->Events.RaiseNotificationTargeted = Events::RaiseNotificationTargeted;
				api->Events.Subscribe = Events::Subscribe;
				api->Events.Unsubscribe = Events::Unsubscribe;

				api->WndProc.Register = RawInput::Register;
				api->WndProc.Deregister = RawInput::Deregister;
				api->WndProc.SendToGameOnly = GameBinds::SendWndProcToGame;

				api->InputBinds.Invoke = InputBinds::InvokeInputBind;
				api->InputBinds.RegisterWithString = InputBinds::RegisterWithString2;
				api->InputBinds.RegisterWithStruct = InputBinds::RegisterWithStruct2;
				api->InputBinds.Deregister = InputBinds::Deregister;

				api->GameBinds.PressAsync = GameBinds::PressAsync;
				api->GameBinds.ReleaseAsync = GameBinds::ReleaseAsync;
				api->GameBinds.InvokeAsync = GameBinds::InvokeAsync;
				api->GameBinds.Press = GameBinds::Press;
				api->GameBinds.Release = GameBinds::Release;
				api->GameBinds.IsBound = GameBinds::IsBound;

				api->DataLink.Get = DataLink::GetResource;
				api->DataLink.Share = DataLink::ShareResource;

				api->Textures.Get = TextureLoader::Get;
				api->Textures.GetOrCreateFromFile = TextureLoader::GetOrCreateFromFile;
				api->Textures.GetOrCreateFromResource = TextureLoader::GetOrCreateFromResource;
				api->Textures.GetOrCreateFromURL = TextureLoader::GetOrCreateFromURL;
				api->Textures.GetOrCreateFromMemory = TextureLoader::GetOrCreateFromMemory;
				api->Textures.LoadFromFile = TextureLoader::LoadFromFile;
				api->Textures.LoadFromResource = TextureLoader::LoadFromResource;
				api->Textures.LoadFromURL = TextureLoader::LoadFromURL;
				api->Textures.LoadFromMemory = TextureLoader::LoadFromMemory;

				api->QuickAccess.Add = UIRoot::QuickAccess::AddShortcut;
				api->QuickAccess.Remove = UIRoot::QuickAccess::RemoveShortcut;
				api->QuickAccess.Notify = UIRoot::QuickAccess::PushNotification;
				api->QuickAccess.AddContextMenu = UIRoot::QuickAccess::AddContextItem2;
				api->QuickAccess.RemoveContextMenu = UIRoot::QuickAccess::RemoveContextItem;

				api->Localization.Translate = Localization::Translate;
				api->Localization.TranslateTo = Localization::TranslateTo;
				api->Localization.SetTranslatedString = Localization::Set;

				api->Fonts.Get = UIRoot::Fonts::Get;
				api->Fonts.Release = UIRoot::Fonts::Release;
				api->Fonts.AddFromFile = UIRoot::Fonts::AddFontFromFile;
				api->Fonts.AddFromResource = UIRoot::Fonts::AddFontFromResource;
				api->Fonts.AddFromMemory = UIRoot::Fonts::AddFontFromMemory;
				api->Fonts.Resize = UIRoot::Fonts::ResizeFont;

				return api;
			}
		}

		return nullptr;
	}

	size_t GetSize(uint32_t aVersion)
	{
		switch (aVersion)
		{
			case 1:
				return sizeof(AddonAPI1_t);
			case 2:
				return sizeof(AddonAPI2_t);
			case 3:
				return sizeof(AddonAPI3_t);
			case 4:
				return sizeof(AddonAPI4_t);
			case 5:
				return sizeof(AddonAPI5_t);
			case 6:
				return sizeof(AddonAPI6_t);
		}

		return 0;
	}
}
