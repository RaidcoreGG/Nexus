///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  QuickAccess.h
/// Description  :  Contains the logic for the Quick Access HUD element.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "imgui/imgui.h"

#include "Host/GW2/Addons/AddNotify.h"
#include "Host/GW2/Addons/API/NexusLink.h"
#include "Engine/Cleanup/RefCleanerBase.h"
#include "Engine/DataLink/DlApi.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Core/Logging/LogChannel.h"
#include "Services/Preferences/PrefSetting.h"
#include "Host/GW2/Mumble/MblReader.h"
#include "QaEnum.h"
#include "QaShortcut.h"
#include "UI/Controls/CtlComponent.h"
#include "UI/Services/Localization/LoclApi.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "UI/Services/Render/RenderMgr.h"

namespace Raidcore::UI
{
	constexpr const char* QA_MENU                    = "Nexus";
	constexpr const char* ICON_NEXUS                 = "ICON_NEXUS";
	constexpr const char* ICON_NEXUS_HOVER           = "ICON_NEXUS_HOVER";
	constexpr const char* ICON_NEXUS_HALLOWEEN       = "ICON_NEXUS_HALLOWEEN";
	constexpr const char* ICON_NEXUS_HALLOWEEN_HOVER = "ICON_NEXUS_HALLOWEEN_HOVER";
	constexpr const char* ICON_NEXUS_XMAS            = "ICON_NEXUS_XMAS";
	constexpr const char* ICON_NEXUS_XMAS_HOVER      = "ICON_NEXUS_XMAS_HOVER";
	constexpr const char* ICON_GENERIC               = "ICON_GENERIC";
	constexpr const char* ICON_GENERIC_HOVER         = "ICON_GENERIC_HOVER";
	constexpr const char* QAKEY_GENERIC              = "Generic";

	class CMainWindow;

	///----------------------------------------------------------------------------------------------------
	/// ShortcutOrder_t Struct
	/// 	Orders shortcuts by identifier, the Nexus menu first.
	///----------------------------------------------------------------------------------------------------
	struct ShortcutOrder_t
	{
		bool operator()(const std::string& aLeft, const std::string& aRight) const
		{
			bool isLeftMenu  = aLeft == QA_MENU;
			bool isRightMenu = aRight == QA_MENU;

			if (isLeftMenu != isRightMenu) { return isLeftMenu; }

			return aLeft < aRight;
		}
	};

	///----------------------------------------------------------------------------------------------------
	/// CQuickAccess Class
	///----------------------------------------------------------------------------------------------------
	class CQuickAccess : public Core::ILogChannel, public UI::IComponent, public virtual Engine::IRefCleaner, public GW2::IAddonStateNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CQuickAccess(
			Engine::CDataLinkApi*              aDataLink,
			Engine::Input::CInputBindApi*      aInputBindApi,
			Engine::Graphics::CTextureLoader*  aTextureService,
			Engine::CLoader*                   aLoader,
			Engine::Graphics::RenderContext_t* aRenderContext,
			UI::CLocalization*                 aLocalization,
			UI::CMainWindow*                   aMainWindow
		);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CQuickAccess();

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Renders the Quick Access.
		///----------------------------------------------------------------------------------------------------
		void Render() override;

		///----------------------------------------------------------------------------------------------------
		/// AddShortcut:
		/// 	Adds a shortcut icon.
		///----------------------------------------------------------------------------------------------------
		void AddShortcut(const char* aIdentifier, const char* aTextureIdentifier, const char* aTextureHoverIdentifier, const char* aInputBindIdentifier, const char* aTooltipText);

		///----------------------------------------------------------------------------------------------------
		/// RemoveShortcut:
		/// 	Removes a shortcut icon.
		///----------------------------------------------------------------------------------------------------
		void RemoveShortcut(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// PushNotification:
		/// 	Adds a notification to a given shortcut icon.
		///----------------------------------------------------------------------------------------------------
		void PushNotification(const char* aIdentifier, const char* aNotificationKey);

		///----------------------------------------------------------------------------------------------------
		/// PopNotification:
		/// 	Removes a notification to a given shortcut icon.
		///----------------------------------------------------------------------------------------------------
		void PopNotification(const char* aIdentifier, const char* aNotificationKey);

		///----------------------------------------------------------------------------------------------------
		/// AddContextItem:
		/// 	Adds a context item to the Nexus shortcut.
		///----------------------------------------------------------------------------------------------------
		void AddContextItem(const char* aIdentifier, UI::GUI_RENDER aShortcutRenderCallback);

		///----------------------------------------------------------------------------------------------------
		/// AddContextItem:
		/// 	Adds a context item to the given shortcut.
		///----------------------------------------------------------------------------------------------------
		void AddContextItem(const char* aIdentifier, const char* aTargetShortcutIdentifier, UI::GUI_RENDER aShortcutRenderCallback);

		///----------------------------------------------------------------------------------------------------
		/// RemoveContextItem:
		/// 	Removes a context item.
		///----------------------------------------------------------------------------------------------------
		void RemoveContextItem(const char* aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// GetShortcutIdentifiers:
		/// 	Returns the identifiers of the shortcuts.
		///----------------------------------------------------------------------------------------------------
		std::vector<std::string> GetShortcutIdentifiers() const;

		///----------------------------------------------------------------------------------------------------
		/// CleanupRefs:
		/// 	Removes all shortcuts and context items matching the address space.
		///----------------------------------------------------------------------------------------------------
		uint32_t CleanupRefs(void* aStartAddress, void* aEndAddress) override;

		///----------------------------------------------------------------------------------------------------
		/// RenderPreview:
		/// 	Renders the shortcuts in the bar's layout, hidden ones dimmed. Clicking one hides or shows it.
		///----------------------------------------------------------------------------------------------------
		void RenderPreview();

		///----------------------------------------------------------------------------------------------------
		/// OnAddonStateNotify:
		/// 	Rechecks invalid shortcuts on addon state change.
		///----------------------------------------------------------------------------------------------------
		void OnAddonStateNotify(GW2::EAddonStateNotify aState, uint32_t aSignature) override;

		private:
		Engine::CDataLinkApi*                         DataLink           {};
		Engine::Input::CInputBindApi*                 InputBindApi       {};
		Engine::Graphics::CTextureLoader*             TextureService     {};
		Engine::CLoader*                              Loader             {};
		Engine::Graphics::RenderContext_t*            RenderContext      {};

		GW2::NexusLinkData_t*                      NexusLink          {};
		Mumble::Data*                         MumbleLink         {};

		UI::CLocalization*                            Language           {};
		UI::CMainWindow*                              MainWindow         {};
		bool                                          IsFestiveDisabled  {};

		mutable std::mutex                    Mutex              {};
		std::atomic<bool>                     IsStale            { true };
		std::map<std::string, CShortcutIcon*, ShortcutOrder_t> Registry{};
		std::map<std::string, ContextItem_t>  OrphanedCallbacks  {};
		std::map<std::string, std::vector<std::string>> OrphanedNotifications{};

		float                                 Opacity            { 0.5f };

		///----------------------------------------------------------------------------------------------------
		/// CalcPosition:
		/// 	Returns the top left of the bar on a screen of the given height at the given UI scaling.
		///----------------------------------------------------------------------------------------------------
		ImVec2 CalcPosition(float aScreenHeight, float aScaling) const;

		///----------------------------------------------------------------------------------------------------
		/// WhereAreMyParents:
		/// 	Returns orphaned context items to their parents.
		///----------------------------------------------------------------------------------------------------
		void WhereAreMyParents();

		///----------------------------------------------------------------------------------------------------
		/// UpdateNexusLink:
		/// 	Updates the nexus link shortcut icon count.
		///----------------------------------------------------------------------------------------------------
		void UpdateNexusLink();

		///----------------------------------------------------------------------------------------------------
		/// ApplySuppression:
		/// 	Applies the suppressed shortcut list to the registered shortcuts.
		///----------------------------------------------------------------------------------------------------
		void ApplySuppression(const std::vector<std::string>& aSuppressedShortcuts);

		///----------------------------------------------------------------------------------------------------
		/// UpdateMenuIcon:
		/// 	Recreates the menu shortcut with the seasonal or the default icon.
		///----------------------------------------------------------------------------------------------------
		void UpdateMenuIcon(bool aDisableFestiveFlair);

		public:
		/* Declared last: they are destroyed first, before the state their change handlers touch. */
		Services::CSetting<bool>                     VerticalLayout     { "QAVertical", false };
		Services::CSetting<EQaVisibility>            Visibility         { "QAVisibility", EQaVisibility::AlwaysShow };
		Services::CSetting<EQaPosition>              Location           { "QALocation", EQaPosition::Extend };
		Services::CSetting<float>                    OffsetX            { "QAOffsetX", 0.0f };
		Services::CSetting<float>                    OffsetY            { "QAOffsetY", 0.0f };
		Services::CSetting<bool>                     OnlyShowOnHover    { "QAOnlyShowOnHover", false };
		Services::CSetting<std::vector<std::string>> SuppressedShortcuts{ "QASuppressedIcons", {}, [this](const std::vector<std::string>& aSuppressedShortcuts)
		{
			this->ApplySuppression(aSuppressedShortcuts);
		} };
		Services::CSetting<bool>                     NotifyChangelog    { "NotifyChangelog", false };
	};
}
