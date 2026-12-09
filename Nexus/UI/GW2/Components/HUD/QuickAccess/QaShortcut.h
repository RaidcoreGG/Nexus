///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  QaShortcut.h
/// Description  :  Contains the structs holding information about a shortcut.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <atomic>
#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "Host/GW2/Addons/API/NexusLink.h"
#include "Engine/Cleanup/RefCleanerBase.h"
#include "Engine/DataLink/DlApi.h"
#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Engine/Inputs/InputBinds/IbNotify.h"
#include "Engine/Loader/Loader.h"
#include "UI/Services/Localization/LoclApi.h"
#include "Engine/Graphics/Textures/TxLoader.h"
#include "Engine/Graphics/Textures/TxTexture.h"
#include "UI/Services/Render/RenderMgr.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// ContextItem_t Struct
	///----------------------------------------------------------------------------------------------------
	struct ContextItem_t
	{
		std::string ParentID = "";
		UI::GUI_RENDER  Callback = nullptr;
	};

	///----------------------------------------------------------------------------------------------------
	/// CShortcutIcon Class
	///----------------------------------------------------------------------------------------------------
	class CShortcutIcon : public virtual Engine::IRefCleaner, public Engine::Input::IInputBindUpdateNotifyHandler
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CShortcutIcon(
			std::string aID,
			std::string aIconID,
			std::string aIconHoverID,
			std::string aInputBindID,
			std::string                       aTooltip,
			Engine::Input::CInputBindApi*     aInputBindApi,
			Engine::Graphics::CTextureLoader* aTextureService,
			Engine::CLoader*                  aLoader,
			Engine::CDataLinkApi*             aDataLink,
			UI::CLocalization*                aLanguage
		);

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		~CShortcutIcon();

		///----------------------------------------------------------------------------------------------------
		/// OnInputBindUpdateNotify:
		/// 	Refreshes the bind text of the tooltip on the next render.
		///----------------------------------------------------------------------------------------------------
		void OnInputBindUpdateNotify() override;

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Renders the icon.
		/// 	Returns true if the icon is active.
		///----------------------------------------------------------------------------------------------------
		bool Render();

		///----------------------------------------------------------------------------------------------------
		/// AddContextItem:
		/// 	Adds a context menu item.
		///----------------------------------------------------------------------------------------------------
		void AddContextItem(std::string aIdentifier, ContextItem_t aContextItem);

		///----------------------------------------------------------------------------------------------------
		/// RemoveContextItem:
		/// 	Removes a context menu item.
		///----------------------------------------------------------------------------------------------------
		void RemoveContextItem(std::string aIdentifier);

		///----------------------------------------------------------------------------------------------------
		/// PushNotifcationSafe:
		/// 	Adds a unique notification key.
		///----------------------------------------------------------------------------------------------------
		void PushNotifcationSafe(std::string aKey);

		///----------------------------------------------------------------------------------------------------
		/// PopNotifcationSafe:
		/// 	Removes a unique notification key.
		///----------------------------------------------------------------------------------------------------
		void PopNotifcationSafe(std::string aKey);

		///----------------------------------------------------------------------------------------------------
		/// IsActive:
		/// 	Returns true if the shortcut is active.
		/// 	Must either have an on-click action or a context menu.
		///----------------------------------------------------------------------------------------------------
		bool IsActive() const;

		///----------------------------------------------------------------------------------------------------
		/// GetIcon:
		/// 	Returns the icon texture, the generic icon if it did not load in time, nullptr while waiting.
		///----------------------------------------------------------------------------------------------------
		Engine::Graphics::Texture_t* GetIcon();

		///----------------------------------------------------------------------------------------------------
		/// SetSuppression:
		/// 	Sets whether the icon should be suppressed or not.
		///----------------------------------------------------------------------------------------------------
		void SetSuppression(bool aSuppress);

		///----------------------------------------------------------------------------------------------------
		/// GetNotificationKeys:
		/// 	Returns a copy of the notification keys.
		///----------------------------------------------------------------------------------------------------
		std::vector<std::string> GetNotificationKeys() const;

		///----------------------------------------------------------------------------------------------------
		/// GetContextMenuItems:
		/// 	Returns a copy of the context menu items.
		///----------------------------------------------------------------------------------------------------
		std::map<std::string, ContextItem_t> GetContextMenuItems() const;

		///----------------------------------------------------------------------------------------------------
		/// CleanupRefs:
		/// 	Removes all context items matching the address space.
		///----------------------------------------------------------------------------------------------------
		uint32_t CleanupRefs(void* aStartAddress, void* aEndAddress) override;

		private:
		std::string                          ID             = "";

		Engine::Input::CInputBindApi*                InputBindApi   = nullptr;
		Engine::Graphics::CTextureLoader*            TextureService = nullptr;
		Engine::CLoader*                             Loader         = nullptr;
		Engine::CDataLinkApi*                        DataLink       = nullptr;
		GW2::NexusLinkData_t*                        NexusLink      = nullptr;
		UI::CLocalization*                           Language       = nullptr;

		std::atomic<bool>                    IsBindTextStale{ true };
		bool                                 IsSuppressed   = false;

		std::string                          IconID         = "";
		Engine::Graphics::Texture_t*         Icon           = nullptr;
		std::string                          IconHoverID    = "";
		Engine::Graphics::Texture_t*         IconHover      = nullptr;
		Engine::Graphics::Texture_t*         FallbackIcon   = nullptr;
		Engine::Graphics::Texture_t*         FallbackHover  = nullptr;

		std::chrono::steady_clock::time_point IconLastAttempt{};
		uint32_t                              IconAttempts   = 0;
		bool                                  IsIconTimedOut = false;

		std::string                          InputBindID    = "";
		std::string                          IBText         = "";
		std::string                          TooltipText    = "";
		bool                                 IsHovering     = false;

		mutable std::mutex                   Mutex;
		std::vector<std::string>             Notifications;
		std::map<std::string, ContextItem_t> ContextItems;

		enum ETexIdx
		{
			Notify1,
			Notify2,
			Notify3,
			Notify4,
			Notify5,
			Notify6,
			Notify7,
			Notify8,
			Notify9,
			NotifyX,
			HasContextMenu,

			COUNT
		};

		Engine::Graphics::Texture_t* Textures[ETexIdx::COUNT] = {};

		///----------------------------------------------------------------------------------------------------
		/// GetNotificationTexture:
		/// 	Returns the texture for the specified amount of notifications.
		///----------------------------------------------------------------------------------------------------
		Engine::Graphics::Texture_t* GetNotificationTexture(uint32_t aAmount);

		///----------------------------------------------------------------------------------------------------
		/// ResolveIcons:
		/// 	Looks up the requested icons once per second. After ten retries missing ones fall back to the generic icons.
		/// 	Returns true if both an icon and a hover icon are available. Mutex must be held.
		///----------------------------------------------------------------------------------------------------
		bool ResolveIcons();

		///----------------------------------------------------------------------------------------------------
		/// GetDisplayIcon:
		/// 	Returns the requested or fallback icon to draw, nullptr while waiting. Mutex must be held.
		///----------------------------------------------------------------------------------------------------
		Engine::Graphics::Texture_t* GetDisplayIcon(bool aIsHovered) const;

		///----------------------------------------------------------------------------------------------------
		/// RenderContextMenu:
		/// 	Renders the context menu associated with the shortcut.
		/// 	Returns true if the context menu is active.
		///----------------------------------------------------------------------------------------------------
		bool RenderContextMenu();

		///----------------------------------------------------------------------------------------------------
		/// PopNotifcation:
		/// 	Removes a unique notification key.
		///----------------------------------------------------------------------------------------------------
		void PopNotifcation(std::string aKey);
	};
}
