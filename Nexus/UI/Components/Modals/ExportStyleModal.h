///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ExportStyleModal.h
/// Description  :  Modal for style exports.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <windows.h>
#include <string>
#include <filesystem>

#include "UI/Controls/CtlModal.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CExportStyleModal Class
	///----------------------------------------------------------------------------------------------------
	class CExportStyleModal : public virtual UI::IModal
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	Saves the presets into aDirectory.
		///----------------------------------------------------------------------------------------------------
		CExportStyleModal(const std::filesystem::path& aDirectory);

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
		/// 	Opens the modal with the code to export.
		///----------------------------------------------------------------------------------------------------
		void Open(const std::string& aBase64Style, UI::ModalResultHandler aOnResult = {});

		private:
		std::filesystem::path Directory;
		std::string           Data;
		char                  PathBuffer[MAX_PATH];
		std::filesystem::path Path;

		///----------------------------------------------------------------------------------------------------
		/// ClearData:
		/// 	Resets the data.
		///----------------------------------------------------------------------------------------------------
		void ClearData();
	};
}
