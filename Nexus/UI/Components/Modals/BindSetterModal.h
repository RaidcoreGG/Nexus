///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BindSetterModal.h
/// Description  :  Modal for InputBind setter.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <functional>
#include <string>

#include "UI/Controls/CtlModal.h"
#include "UI/Services/Binds/BindsMgr.h"
#include "Engine/Inputs/InputBinds/IbBind.h"

namespace Raidcore::Engine::Input
{
	class CInputBindApi;
}

namespace Raidcore::UI
{
	class CLocalization;

	///----------------------------------------------------------------------------------------------------
	/// CBindSetterModal Class
	///----------------------------------------------------------------------------------------------------
	class CBindSetterModal : public virtual UI::IModal
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CBindSetterModal(Engine::Input::CInputBindApi* aInputBindApi, UI::CLocalization* aLanguage);

		///----------------------------------------------------------------------------------------------------
		/// RenderContent:
		/// 	Render function of modal contents.
		///----------------------------------------------------------------------------------------------------
		void RenderContent() override;

		///----------------------------------------------------------------------------------------------------
		/// OnOpening:
		/// 	Override open to retrieve the bind text of the to be edited bind.
		///----------------------------------------------------------------------------------------------------
		void OnOpening() override;

		///----------------------------------------------------------------------------------------------------
		/// OnClosing:
		/// 	Override close to process result and reset variables.
		///----------------------------------------------------------------------------------------------------
		void OnClosing() override;

		///----------------------------------------------------------------------------------------------------
		/// Open:
		/// 	Opens the modal with a Nexus bind as editing target.
		///----------------------------------------------------------------------------------------------------
		void Open(std::string aBindIdentifier, UI::ModalResultHandler aOnResult = {});

		///----------------------------------------------------------------------------------------------------
		/// Open:
		/// 	Opens the modal for a bind Nexus does not own, e.g. a game bind. aApply receives the captured
		/// 	bind, or an empty one to unbind.
		///----------------------------------------------------------------------------------------------------
		void Open(std::string aDisplayName, const Engine::Input::Bind_t& aCurrent, std::function<void(const Engine::Input::Bind_t&)> aApply, UI::ModalResultHandler aOnResult = {});

		private:
		Engine::Input::CInputBindApi* InputBindApi = nullptr;
		UI::CLocalization*            Language     = nullptr;
		UI::EBindEditType      Type             = UI::EBindEditType::None;
		std::string        NexusBindID      = {};
		std::string        CustomName       = {};
		Engine::Input::Bind_t CustomBind    = {};
		std::function<void(const Engine::Input::Bind_t&)> CustomApply;
		std::string        PreviousBindText = {};

		Engine::Input::Bind_t Capture          = {};
		std::string        BindConflict     = {};

		///----------------------------------------------------------------------------------------------------
		/// SetTitle:
		/// 	Custom title setting, so that the caption says "Set Input Bind: <KEYNAME>".
		///----------------------------------------------------------------------------------------------------
		void SetTitle();
	};
}
