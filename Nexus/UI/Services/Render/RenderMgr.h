///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RenderMgr.h
/// Description  :  Contains the implementation for render callbacks.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdint>
#include <mutex>
#include <vector>

#include "Engine/Cleanup/RefCleanerBase.h"

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// ERenderType Enumeration
	///----------------------------------------------------------------------------------------------------
	enum class ERenderType : uint32_t
	{
		PreRender,
		Render,
		PostRender,
		OptionsRender,

		COUNT
	};

	typedef void (*GUI_RENDER)();

	///----------------------------------------------------------------------------------------------------
	/// CRenderMgr Class
	///----------------------------------------------------------------------------------------------------
	class CRenderMgr : public virtual Engine::IRefCleaner
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// ctor
		///----------------------------------------------------------------------------------------------------
		CRenderMgr();

		///----------------------------------------------------------------------------------------------------
		/// dtor
		///----------------------------------------------------------------------------------------------------
		virtual ~CRenderMgr();

		///----------------------------------------------------------------------------------------------------
		/// Register:
		/// 	Registers the provided Render callback.
		///----------------------------------------------------------------------------------------------------
		void Register(ERenderType aRenderType, GUI_RENDER aRenderCallback);

		///----------------------------------------------------------------------------------------------------
		/// Deregister:
		/// 	Deregisters the provided Render callback.
		///----------------------------------------------------------------------------------------------------
		void Deregister(GUI_RENDER aRenderCallback);

		///----------------------------------------------------------------------------------------------------
		/// CleanupRefs:
		/// 	Removes all registered render callbacks and close-on-escape hooks that match the address space.
		///----------------------------------------------------------------------------------------------------
		uint32_t CleanupRefs(void* aStartAddress, void* aEndAddress) override;

		///----------------------------------------------------------------------------------------------------
		/// GetRenderCallbacks:
		/// 	Returns a copy of the specified callbacks.
		///----------------------------------------------------------------------------------------------------
		const std::vector<GUI_RENDER>& GetRenderCallbacks(ERenderType aRenderType) const;

		///----------------------------------------------------------------------------------------------------
		/// Lock:
		/// 	Locks the registry, e.g. for a whole frame so no callback is removed while it is invoked.
		///----------------------------------------------------------------------------------------------------
		[[nodiscard]] std::lock_guard<std::mutex> Lock();

		protected:
		std::mutex              RenderMutex;
		std::vector<GUI_RENDER> Registry[static_cast<uint32_t>(ERenderType::COUNT)];
	};
}
