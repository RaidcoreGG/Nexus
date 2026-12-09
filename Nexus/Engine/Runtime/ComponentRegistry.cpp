///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ComponentRegistry.cpp
/// Description  :  Contains the registry that creates the runtime's components in dependency order.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ComponentRegistry.h"

#include "Core/Logging/LogApi.h"

namespace Raidcore::Engine
{
	constexpr const char* CH_COMPONENTS = "Components";

	CComponentRegistry::~CComponentRegistry()
	{
		this->Destroy();
	}

	void CComponentRegistry::Create()
	{
		assert(this->State.load() == EState::Registering && "Create once.");

		this->State = EState::Creating;

		for (size_t i = 0; i < this->Entries.size(); i++)
		{
			this->Construct(i);
		}

		this->State = EState::Created;
	}

	void CComponentRegistry::Destroy()
	{
		if (this->State.load() != EState::Created)
		{
			return;
		}

		/* Set first, so a destructor reaching for another component asserts instead of getting one mid-teardown. */
		this->State = EState::Destroyed;

		for (auto it = this->Order.rbegin(); it != this->Order.rend(); ++it)
		{
			Core::LogDebug(CH_COMPONENTS, "Destroying %s", this->Entries[*it].Name);
			this->Entries[*it].Instance.reset();
		}

		this->Order.clear();
	}

	const CComponentRegistry::Entry_t* CComponentRegistry::Find(TypeId_t aType) const
	{
		auto it = this->Indices.find(aType);

		if (it == this->Indices.end())
		{
			assert(false && "Component not registered.");
			return nullptr;
		}

		return &this->Entries[it->second];
	}

	void* CComponentRegistry::Resolve(TypeId_t aType)
	{
		assert(this->State.load() == EState::Creating && "Resolve only inside a factory.");

		auto it = this->Indices.find(aType);

		if (it == this->Indices.end())
		{
			assert(false && "Component not registered.");
			return nullptr;
		}

		this->Construct(it->second);

		return this->Entries[it->second].Instance.get();
	}

	void CComponentRegistry::Construct(size_t aIndex)
	{
		Entry_t& entry = this->Entries[aIndex];

		if (entry.State == EEntryState::Constructed)
		{
			return;
		}

		if (entry.State == EEntryState::Constructing)
		{
			assert(false && "Component dependency cycle.");
			return;
		}

		entry.State = EEntryState::Constructing;

		CResolver resolver(*this);
		entry.Instance = entry.Factory(resolver);

		entry.State = EEntryState::Constructed;
		this->Order.push_back(aIndex);

		Core::LogDebug(CH_COMPONENTS, "Constructed #%zu: %s", this->Order.size(), entry.Name);
	}
}
