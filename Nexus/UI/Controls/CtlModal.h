///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlModal.h
/// Description  :  Contains the functionality for a modal dialog/window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <functional>
#include <string>

#include "imgui/imgui.h"

#include "UI/Services/Localization/LoclText.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// EModalResult Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class EModalResult
	{
		None,
		OK,
		Primary = OK,
		Secondary,
		Cancel,
	};

	using ModalResultHandler = std::function<void(EModalResult)>;

	///----------------------------------------------------------------------------------------------------
	/// IModal Interface Class
	///----------------------------------------------------------------------------------------------------
	class IModal
	{
		public:
		virtual ~IModal() = default;

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Render callback for the modal, centered on aCenter. Invokes the result handler when the modal closed.
		///----------------------------------------------------------------------------------------------------
		void Render(ImVec2 aCenter);

		///----------------------------------------------------------------------------------------------------
		/// GetName:
		/// 	Returns the name of the modal.
		///----------------------------------------------------------------------------------------------------
		std::string GetName() const;

		///----------------------------------------------------------------------------------------------------
		/// GetID:
		/// 	Gets the ID of the modal.
		///----------------------------------------------------------------------------------------------------
		const std::string& GetID() const;

		///----------------------------------------------------------------------------------------------------
		/// GetDisplayName:
		/// 	Gets the translated display name of the modal, including its suffix.
		///----------------------------------------------------------------------------------------------------
		std::string GetDisplayName() const;

		///----------------------------------------------------------------------------------------------------
		/// GetResult:
		/// 	Gets the result of the modal.
		///----------------------------------------------------------------------------------------------------
		EModalResult GetResult() const;

		protected:
		///----------------------------------------------------------------------------------------------------
		/// OpenModal:
		/// 	Notifies the modal that it should open next frame. The handler receives the result once it closed.
		///----------------------------------------------------------------------------------------------------
		void OpenModal(ModalResultHandler aOnResult);

		///----------------------------------------------------------------------------------------------------
		/// SetID:
		/// 	Sets the ID of the modal.
		///----------------------------------------------------------------------------------------------------
		void SetID(std::string aID);

		///----------------------------------------------------------------------------------------------------
		/// SetDisplayName:
		/// 	Sets the display name of the modal. The suffix is shown untranslated after it, e.g. an addon name.
		///----------------------------------------------------------------------------------------------------
		void SetDisplayName(UI::CText aDisplayName, std::string aSuffix = {});

		///----------------------------------------------------------------------------------------------------
		/// SetResult:
		/// 	Sets the result of the modal.
		///----------------------------------------------------------------------------------------------------
		void SetResult(EModalResult aResult);

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Callback for the modal contents.
		///----------------------------------------------------------------------------------------------------
		virtual void RenderContent() = 0;

		///----------------------------------------------------------------------------------------------------
		/// OnOpening:
		/// 	Callback on opening of the modal.
		///----------------------------------------------------------------------------------------------------
		virtual void OnOpening() { /* nop */ }

		///----------------------------------------------------------------------------------------------------
		/// OnClosing:
		/// 	Callback on closing of the modal.
		/// 	If the result is reset to EModalResult::None, the closing will be cancelled.
		///----------------------------------------------------------------------------------------------------
		virtual void OnClosing() { /* nop */ }

		private:
		std::string  ID;
		UI::CText        DisplayName;
		std::string  DisplayNameSuffix;
		EModalResult Result              = EModalResult::None;
		bool         ShouldOpenNextFrame = false;
		ModalResultHandler OnResult;
	};
}
