///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LoadConfirmationModal.h
/// Description  :  Modal for addon load confirmation.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <filesystem>

#include "UI/Controls/CtlModal.h"
#include "Host/GW2/Addons/Config/Config.h"

namespace Raidcore::Engine
{
	class CLoader;
}

namespace Raidcore::GW2
{
	class CConfigMgr;
}

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CLoadConfirmationModal Class
	///----------------------------------------------------------------------------------------------------
	class CLoadConfirmationModal : public virtual UI::IModal
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CLoadConfirmationModal(Engine::CLoader* aLoader, GW2::CConfigMgr* aConfigMgr);

		///----------------------------------------------------------------------------------------------------
		/// RenderContent:
		/// 	Render function of modal contents.
		///----------------------------------------------------------------------------------------------------
		void RenderContent() override;

		///----------------------------------------------------------------------------------------------------
		/// OnClosing:
		/// 	Override close to process result and reset variables.
		///----------------------------------------------------------------------------------------------------
		void OnClosing() override;

		///----------------------------------------------------------------------------------------------------
		/// Open:
		/// 	Opens the modal for the addon to load.
		///----------------------------------------------------------------------------------------------------
		void Open(GW2::Config_t* aConfig, std::string aName, std::filesystem::path aPath, UI::ModalResultHandler aOnResult = {});

		private:
		Engine::CLoader*           Loader    = nullptr;
		GW2::CConfigMgr*           ConfigMgr = nullptr;
		GW2::Config_t*             Config = nullptr;
		std::string           Name;
		std::filesystem::path Path;

		///----------------------------------------------------------------------------------------------------
		/// SetTitle:
		/// 	Custom title setting, so that the caption says "Load addon: <ADDONNAME>".
		///----------------------------------------------------------------------------------------------------
		void SetTitle();
	};
}
