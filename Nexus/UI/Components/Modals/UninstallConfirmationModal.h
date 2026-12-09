///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  UninstallConfirmationModal.h
/// Description  :  Modal for addon uninstall confirmation.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <filesystem>

#include "UI/Controls/CtlModal.h"

namespace Raidcore::Engine
{
	class CLoader;
}

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CUninstallConfirmationModal Class
	///----------------------------------------------------------------------------------------------------
	class CUninstallConfirmationModal : public virtual UI::IModal
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CUninstallConfirmationModal(Engine::CLoader* aLoader);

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
		/// 	Opens the modal for the addon to uninstall.
		///----------------------------------------------------------------------------------------------------
		void Open(std::string aName, std::filesystem::path aPath, UI::ModalResultHandler aOnResult = {});

		private:
		Engine::CLoader*      Loader = nullptr;
		std::string           Name;
		std::filesystem::path Path;

		///----------------------------------------------------------------------------------------------------
		/// SetTitle:
		/// 	Custom title setting, so that the caption says "Uninstall addon: <ADDONNAME>".
		///----------------------------------------------------------------------------------------------------
		void SetTitle();
	};
}
