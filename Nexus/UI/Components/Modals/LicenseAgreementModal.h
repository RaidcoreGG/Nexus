///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LicenseAgreementModal.h
/// Description  :  Modal for license agreement.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <filesystem>

#include "Services/Preferences/PrefSetting.h"
#include "UI/Controls/CtlModal.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CLicenseAgreementModal Class
	///----------------------------------------------------------------------------------------------------
	class CLicenseAgreementModal : public virtual UI::IModal
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CLicenseAgreementModal();

		///----------------------------------------------------------------------------------------------------
		/// RenderContent:
		/// 	Render function of modal contents.
		///----------------------------------------------------------------------------------------------------
		void RenderContent() override;

		///----------------------------------------------------------------------------------------------------
		/// OnClosing:
		/// 	Override close to process result.
		///----------------------------------------------------------------------------------------------------
		void OnClosing() override;

		///----------------------------------------------------------------------------------------------------
		/// Open:
		/// 	Opens the modal.
		///----------------------------------------------------------------------------------------------------
		void Open(UI::ModalResultHandler aOnResult = {});

		Services::CSetting<bool> Accepted{ "AcceptEULA", false };

		private:
		std::filesystem::path    Module;
	};
}
