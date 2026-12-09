///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  BindsMgr.cpp
/// Description  :  Contains the implementation to display InputBinds.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "BindsMgr.h"

#include "Engine/Inputs/InputBinds/IbApi.h"
#include "Engine/Loader/Loader.h"
#include "BindText.h"

namespace Raidcore::UI
{
	CBindsMgr::CBindsMgr(Engine::Input::CInputBindApi* aInputBindApi, Engine::CLoader* aLoader)
	{
		this->InputBindApi = aInputBindApi;
		this->Loader       = aLoader;

		this->Attach();
	}

	CBindsMgr::~CBindsMgr()
	{
		this->Detach();
	}

	void CBindsMgr::OnInputBindUpdateNotify()
	{
		this->IsStale = true;
	}

	void CBindsMgr::Refresh()
	{
		if (!this->IsStale.exchange(false)) { return; }

		this->UpdateDisplayInputBinds();
	}

	std::vector<InputBindCategory_t> CBindsMgr::GetInputBinds()
	{
		const std::lock_guard<std::mutex> lock(this->DisplayBindsMutex);
		this->Refresh();

		return this->DisplayInputBinds;
	}

	std::unordered_map<std::string, InputBindPacked_t> CBindsMgr::GetInputBinds(const std::string& aCategory)
	{
		const std::lock_guard<std::mutex> lock(this->DisplayBindsMutex);
		this->Refresh();

		auto it = std::find_if(this->DisplayInputBinds.begin(), this->DisplayInputBinds.end(), [aCategory](InputBindCategory_t cat) {
			return cat.Name == aCategory;
		});

		if (it != this->DisplayInputBinds.end())
		{
			return it->InputBinds;
		}

		return {};
	}

	void CBindsMgr::UpdateDisplayInputBinds()
	{
		this->DisplayInputBinds.clear();

		Engine::Input::CInputBindApi* inputBindApi = this->InputBindApi;
		Engine::CLoader*              loader       = this->Loader;

		/* copy of all InputBinds */
		std::map<std::string, Engine::Input::IbMapping_t> InputBindRegistry = inputBindApi->GetRegistry();

		/* acquire categories */
		for (auto& [identifier, inputBind] : InputBindRegistry)
		{
			std::string owner = "(null)";

			Engine::IAddon* iaddon = loader->GetOwner(inputBind.Handler_DownOnlyAsync);

			if (iaddon)
			{
				owner = iaddon->GetName();
			}
			else
			{
				/* If no owner found, but a pointer is set, we assume Nexus owns it. */
				if (inputBind.Handler_DownOnlyAsync)
				{
					owner = "Nexus";
				}
			}

			auto it = std::find_if(this->DisplayInputBinds.begin(), this->DisplayInputBinds.end(), [owner](InputBindCategory_t category) { return category.Name == owner; });

			if (it == this->DisplayInputBinds.end())
			{
				InputBindCategory_t cat{};
				cat.Name = owner;
				cat.InputBinds[identifier] =
				{
					IBToString(inputBind.Bind, true),
					inputBind
				};
				this->DisplayInputBinds.push_back(cat);
			}
			else
			{
				it->InputBinds[identifier] =
				{
					IBToString(inputBind.Bind, true),
					inputBind
				};
			}
		}

		/* sort input binds. */
		std::sort(this->DisplayInputBinds.begin(), this->DisplayInputBinds.end(), [](InputBindCategory_t& lhs, InputBindCategory_t& rhs)
		{
			// Nexus first
			if (lhs.Name == "Nexus") return true;
			if (rhs.Name == "Nexus") return false;

			// Inactive second
			if (lhs.Name == "(null)") return true;
			if (rhs.Name == "(null)") return false;

			/* Rest alphabetical */
			return lhs.Name < rhs.Name;
		});
	}
}
