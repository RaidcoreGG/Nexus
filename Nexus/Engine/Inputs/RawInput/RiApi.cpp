///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  RiApi.cpp
/// Description  :  API for WndProc callbacks/hooks.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "RiApi.h"

#include "Engine/Diagnostics/Profiler.h"
#include "Engine/Diagnostics/ProfileNames.h"

namespace Raidcore::Engine::Input
{
	CRawInputApi::CRawInputApi() : Engine::IRefCleaner("RawInputApi")
	{
		this->Attach(WNDPROC_PRIO_ADDONS);
	}

	CRawInputApi::~CRawInputApi()
	{
		this->Detach();
	}

	UINT CRawInputApi::OnWndProcNotify(HWND& hWnd, UINT& uMsg, WPARAM& wParam, LPARAM& lParam)
	{
		const std::lock_guard<std::recursive_mutex> lock(this->Mutex);

		std::shared_ptr<const std::vector<WNDPROC_CALLBACK>> registry = this->Registry;

		for (WNDPROC_CALLBACK wndprocCb : *registry)
		{
			PROFILE_SCOPE("WndProc/" + Raidcore::Engine::Diagnostics::GetModuleName(wndprocCb));

			if (wndprocCb(hWnd, uMsg, wParam, lParam) == 0)
			{
				return NOTIFY_CONSUMED;
			}
		}

		return 1;
	}

	void CRawInputApi::Register(WNDPROC_CALLBACK aWndProcCallback)
	{
		const std::lock_guard<std::recursive_mutex> lock(this->Mutex);

		std::shared_ptr<std::vector<WNDPROC_CALLBACK>> registry = std::make_shared<std::vector<WNDPROC_CALLBACK>>(*this->Registry);
		registry->push_back(aWndProcCallback);
		this->Registry = registry;
	}

	void CRawInputApi::Deregister(WNDPROC_CALLBACK aWndProcCallback)
	{
		const std::lock_guard<std::recursive_mutex> lock(this->Mutex);

		std::shared_ptr<std::vector<WNDPROC_CALLBACK>> registry = std::make_shared<std::vector<WNDPROC_CALLBACK>>(*this->Registry);
		std::erase(*registry, aWndProcCallback);
		this->Registry = registry;
	}

	uint32_t CRawInputApi::CleanupRefs(void* aStartAddress, void* aEndAddress)
	{
		const std::lock_guard<std::recursive_mutex> lock(this->Mutex);

		std::shared_ptr<std::vector<WNDPROC_CALLBACK>> registry = std::make_shared<std::vector<WNDPROC_CALLBACK>>(*this->Registry);

		size_t removed = std::erase_if(*registry, [aStartAddress, aEndAddress](WNDPROC_CALLBACK aCallback)
		{
			return aCallback >= aStartAddress && aCallback <= aEndAddress;
		});

		this->Registry = registry;

		return static_cast<uint32_t>(removed);
	}
}
