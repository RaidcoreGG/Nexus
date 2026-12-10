///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Proxy.cpp
/// Description  :  Implementation of proxy functions.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Proxy.h"

#include "Engine/Runtime/Runtime.h"

namespace Raidcore::Proxy
{
	static EProxyFunction s_EntryFunction = EProxyFunction::NONE;

	void Initialize(EProxyFunction aEntryFunction)
	{
		if (s_EntryFunction != EProxyFunction::NONE)
		{
			return;
		}

		s_EntryFunction = aEntryFunction;
		if (Engine::CRuntime* runtime = Engine::CRuntime::Get())
		{
			runtime->Initialize();
		}
	}

	EProxyFunction GetEntryFunction()
	{
		return s_EntryFunction;
	}
}
