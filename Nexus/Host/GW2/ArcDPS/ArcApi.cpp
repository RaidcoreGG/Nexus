///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ArcApi.cpp
/// Description  :  API to call native ArcDPS functions.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ArcApi.h"

#include "ArcExtensionDef.h"
#include "Core/Platform/Windows/Exe/ExeModule.h"

namespace Raidcore::GW2::ArcDPS
{
	/* The ArcDPS callback takes no context. */
	static CArcApi* s_ArcApi = nullptr;

	static void s_ReceiveExtension(ArcDPS::ExtensionDefRaw_t* aExtensionDef)
	{
		if (!s_ArcApi) { return; }

		s_ArcApi->ReceiveExtension(aExtensionDef);
	}

	CArcApi::CArcApi(const Engine::CPaths* aPaths)
	{
		this->Paths = aPaths;

		s_ArcApi = this;
	}

	CArcApi::~CArcApi()
	{
		s_ArcApi = nullptr;

		this->Functions = {};

		if (this->Module)
		{
			FreeLibrary(this->Module);
		}
	}

	bool CArcApi::IsInitialized()
	{
		return this->Module != nullptr;
	}

	void CArcApi::Initialize(HMODULE aArcdpsModule)
	{
		if (!this->BuildFunctionTable(aArcdpsModule))
		{
			throw "Incompatible Module. Missing Functions.";
		}

		char path[MAX_PATH]{};
		GetModuleFileNameA(aArcdpsModule, path, sizeof(path));

		this->Module = LoadLibraryA(path);
	}

	bool CArcApi::TryDetect()
	{
		if (this->IsInitialized())
		{
			return true;
		}

		/* Based on whether Nexus is chainload or primary d3d11, return the other to check against it. */
		char systemDir[MAX_PATH]{};
		GetSystemDirectoryA(systemDir, MAX_PATH);

		std::filesystem::path system    = std::filesystem::path(systemDir) / "d3d11.dll";
		std::filesystem::path chainload = this->Paths->GetRootDirectory() / "d3d11_chainload.dll";
		std::filesystem::path d3d11     = system == Core::Windows::GetModulePath(Core::Windows::GetCurrentModule()) ? chainload : system;

		if (std::filesystem::exists(d3d11))
		{
			HMODULE hModule = GetModuleHandleA(d3d11.string().c_str());

			try
			{
				if (hModule && this->BuildFunctionTable(hModule))
				{
					/* Increment refcount. */
					this->Module = LoadLibraryA(d3d11.string().c_str());
					return true;
				}
			}
			catch (...) { /* nop: D3D11 might just simply be something else. */ }
		}

		std::filesystem::path arc_al = this->Paths->GetAddonsDirectory() / "arcdps/gw2addon_arcdps.dll";

		if (std::filesystem::exists(arc_al))
		{
			HMODULE hModule = GetModuleHandleA(arc_al.string().c_str());

			if (hModule && this->BuildFunctionTable(hModule))
			{
				/* Increment refcount. */
				this->Module = LoadLibraryA(arc_al.string().c_str());
				return true;
			}
		}

		return false;
	}

	std::filesystem::path CArcApi::GetArcIniPath()
	{
		if (!this->IsInitialized()) { return std::filesystem::path(); }

		std::filesystem::path path = this->Functions.GetArcIniPath();
		return path;
	}

	void CArcApi::LogToFile(char* aMessage)
	{
		if (!this->IsInitialized()) { return; }

		this->Functions.LogToFile(aMessage);
	}

	void CArcApi::LogToWindow(char* aMessage)
	{
		if (!this->IsInitialized()) { return; }

		this->Functions.LogToWindow(aMessage);
	}

	ArcDPS::UiFlags_t CArcApi::GetUIFlags()
	{
		if (!this->IsInitialized()) { return ArcDPS::UiFlags_t(); }

		return this->Functions.GetUIFlags();
	}

	ArcDPS::Modifiers_t CArcApi::GetModifiers()
	{
		if (!this->IsInitialized()) { return ArcDPS::Modifiers_t(); }

		return this->Functions.GetModifiers();
	}

	ArcDPS::EAddExtResult CArcApi::AddExtension(HMODULE aModule)
	{
		if (!this->IsInitialized()) { return ArcDPS::EAddExtResult::NotInitialized; }

		return this->Functions.AddExtension(aModule);
	}

	void CArcApi::FreeExtension(uint32_t aSignature)
	{
		if (!this->IsInitialized()) { return; }

		this->Functions.FreeExtension(aSignature);
	}

	void CArcApi::PollExtensions()
	{
		if (!this->IsInitialized()) { return; }


		this->Functions.ListExtensions(s_ReceiveExtension);
	}

	void CArcApi::ReceiveExtension(ArcDPS::ExtensionDefRaw_t* aExtensionDef)
	{
		if (!this->IsInitialized()) { return; }

		throw "Not Implemented";

		/* They need to be added to the loader from here. */
		/* If they are inside /addons, they are probably already tracked. */
		/* If they are outside of /addons though, it's nice to track them. */
	}

	bool CArcApi::BuildFunctionTable(HMODULE aArcdpsModule)
	{
		FuncTable_t funcs{};

		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.GetArcIniPath,  "e0")             == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.LogToFile,      "e3")             == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.LogToWindow,    "e8")             == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.GetUIFlags,     "e6")             == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.GetModifiers,   "e7")             == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.AddExtension,   "addextension2")  == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.FreeExtension,  "freeextension2") == false) { return false; }
		if (Core::Windows::FindFunction(aArcdpsModule, &funcs.ListExtensions, "listextension")  == false) { return false; }

		/* Store the built function table. */
		this->Functions = funcs;

		return true;
	}
}
