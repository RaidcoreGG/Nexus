///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CmAddon.h
/// Description  :  Context menu for addons.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include "AddonListing.h"
#include "Engine/Loader/LdrAddonBase.h"
#include "UI/Controls/CtlContextMenu.h"
#include "UI/Controls/CtlModal.h"

namespace Raidcore::GW2
{
	class CConfigMgr;
}

namespace Raidcore::UI
{
	class CUninstallConfirmationModal;

	///----------------------------------------------------------------------------------------------------
	/// CLoadConfirmationModal Class
	///----------------------------------------------------------------------------------------------------
	class CAddonContextMenu : public virtual UI::IContextMenu
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	The uninstall entry opens the uninstall modal, its result goes to aOnUninstallResult.
		///----------------------------------------------------------------------------------------------------
		CAddonContextMenu(GW2::CConfigMgr* aConfigMgr, UI::CUninstallConfirmationModal* aUninstall, UI::ModalResultHandler aOnUninstallResult);

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Callback for the context menu contents.
		///----------------------------------------------------------------------------------------------------
		void RenderContent() override;

		///----------------------------------------------------------------------------------------------------
		/// SetContent:
		/// 	Sets the underlying context menu data.
		///----------------------------------------------------------------------------------------------------
		void SetContent(AddonListing_t& aAddonData);

		///----------------------------------------------------------------------------------------------------
		/// ReleaseAddon:
		/// 	Drops the addon, if the menu shows it.
		///----------------------------------------------------------------------------------------------------
		void ReleaseAddon(const Engine::IAddon* aAddon);

		private:
		GW2::CConfigMgr*       ConfigMgr = nullptr;
		UI::CUninstallConfirmationModal* Uninstall = nullptr;
		GW2::CAddon*           Addon = nullptr;
		bool                   CanUpdate = false;
		UI::ModalResultHandler OnUninstallResult{};
	};
}
