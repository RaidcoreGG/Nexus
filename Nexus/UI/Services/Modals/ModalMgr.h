///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ModalMgr.h
/// Description  :  Owns and draws the modals of the UI.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <memory>
#include <utility>
#include <vector>

#include "Engine/Graphics/Renderer/RdrContext.h"
#include "UI/Controls/CtlModal.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// CModalMgr Class
	///----------------------------------------------------------------------------------------------------
	class CModalMgr
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CModalMgr(Engine::Graphics::RenderContext_t* aRenderContext);

		///----------------------------------------------------------------------------------------------------
		/// Add:
		/// 	Creates a modal and keeps it until the manager is destroyed. Returns the modal for the
		/// 	components that open it. Only before the first frame.
		///----------------------------------------------------------------------------------------------------
		template<typename T, typename... Args>
		T* Add(Args&&... aArgs)
		{
			std::unique_ptr<T> modal = std::make_unique<T>(std::forward<Args>(aArgs)...);
			T* result = modal.get();
			this->Modals.push_back(std::move(modal));
			return result;
		}

		///----------------------------------------------------------------------------------------------------
		/// Render:
		/// 	Renders every open modal, in the order they were added.
		///----------------------------------------------------------------------------------------------------
		void Render();

		private:
		Engine::Graphics::RenderContext_t*   RenderContext = nullptr;
		std::vector<std::unique_ptr<IModal>> Modals;
	};
}
