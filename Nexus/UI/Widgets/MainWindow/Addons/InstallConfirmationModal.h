///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  InstallConfirmationModal.h
/// Description  :  Modal for addon install confirmation with its dependencies.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "UI/Controls/CtlModal.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// InstallDependency_t Struct
	///----------------------------------------------------------------------------------------------------
	struct InstallDependency_t
	{
		uint32_t    Signature  = 0;
		std::string Name;
		bool        IsListed   = false;   /* Unlisted dependencies are shown, but cannot be installed. */
		bool        IsSelected = false;
	};

	///----------------------------------------------------------------------------------------------------
	/// CInstallConfirmationModal Class
	///----------------------------------------------------------------------------------------------------
	class CInstallConfirmationModal : public virtual UI::IModal
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CInstallConfirmationModal();

		///----------------------------------------------------------------------------------------------------
		/// RenderContent:
		/// 	Render function of modal contents.
		///----------------------------------------------------------------------------------------------------
		void RenderContent() override;

		///----------------------------------------------------------------------------------------------------
		/// OnClosing:
		/// 	Installs the addon, its required and the selected optional dependencies on OK.
		///----------------------------------------------------------------------------------------------------
		void OnClosing() override;

		///----------------------------------------------------------------------------------------------------
		/// SetTarget:
		/// 	Sets the addon to install and its missing dependencies, then opens the modal.
		///----------------------------------------------------------------------------------------------------
		void SetTarget(
			uint32_t                         aSignature,
			std::string                      aName,
			std::vector<InstallDependency_t> aRequired,
			std::vector<InstallDependency_t> aOptional
		);

		private:
		uint32_t                         Signature = 0;
		std::string                      Name;
		std::vector<InstallDependency_t> Required;
		std::vector<InstallDependency_t> Optional;
	};
}
