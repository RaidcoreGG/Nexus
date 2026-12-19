///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  ImeCandidates.cpp
/// Description  :  Reads the IME candidate list and draws it with ImGui.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "ImeCandidates.h"

#include <algorithm>
#include <imm.h>
#include <msctf.h>
#include <wrl/client.h>

#include "Core/Basics/Str.h"

using Microsoft::WRL::ComPtr;

namespace Raidcore::UI
{
	/* Fallback page size for IMEs that report none. */
	static constexpr UINT DEFAULT_PAGE_SIZE = 9;

	static bool QueryTsfCandidates(ImeCandidates_t& aCandidates)
	{
		/* The thread manager is a per-thread singleton: this returns the one the game activated in UI-less mode. */
		ComPtr<ITfThreadMgr> threadMgr;
		if (FAILED(CoCreateInstance(CLSID_TF_ThreadMgr, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&threadMgr)))) { return false; }

		ComPtr<ITfUIElementMgr> elementMgr;
		if (FAILED(threadMgr.As(&elementMgr))) { return false; }

		ComPtr<IEnumTfUIElements> elements;
		if (FAILED(elementMgr->EnumUIElements(&elements))) { return false; }

		ComPtr<ITfUIElement> element;
		ULONG                fetched = 0;

		while (elements->Next(1, &element, &fetched) == S_OK && fetched == 1)
		{
			ComPtr<ITfCandidateListUIElement> list;
			if (FAILED(element.As(&list))) { continue; }

			UINT count = 0;
			if (FAILED(list->GetCount(&count)) || count == 0) { continue; }

			UINT selection = 0;
			list->GetSelection(&selection);

			UINT pageStart = 0;
			UINT pageEnd   = count;

			UINT pageCount = 0;
			if (SUCCEEDED(list->GetPageIndex(nullptr, 0, &pageCount)) && pageCount > 0)
			{
				std::vector<UINT> pages(pageCount);
				UINT              currentPage = 0;

				if (SUCCEEDED(list->GetPageIndex(pages.data(), pageCount, &pageCount)) &&
					SUCCEEDED(list->GetCurrentPage(&currentPage)) &&
					currentPage < pageCount)
				{
					pageStart = pages[currentPage];
					pageEnd   = currentPage + 1 < pageCount ? pages[currentPage + 1] : count;
				}
			}
			else
			{
				pageStart = selection - selection % DEFAULT_PAGE_SIZE;
				pageEnd   = (std::min)(pageStart + DEFAULT_PAGE_SIZE, count);
			}

			for (UINT i = pageStart; i < pageEnd && i < count; i++)
			{
				BSTR text = nullptr;
				if (SUCCEEDED(list->GetString(i, &text)) && text)
				{
					aCandidates.Items.push_back(Core::Str::ToString(std::wstring(text, SysStringLen(text))));
					SysFreeString(text);
				}
				else
				{
					aCandidates.Items.emplace_back();
				}
			}

			aCandidates.Selected = selection >= pageStart && selection < pageEnd ? static_cast<int>(selection - pageStart) : -1;
			return !aCandidates.Items.empty();
		}

		return false;
	}

	static bool QueryImmCandidates(HWND aWindow, ImeCandidates_t& aCandidates)
	{
		HIMC himc = ImmGetContext(aWindow);
		if (!himc) { return false; }

		const DWORD size = ImmGetCandidateListW(himc, 0, nullptr, 0);

		if (size >= sizeof(CANDIDATELIST))
		{
			std::vector<BYTE> buffer(size);
			const CANDIDATELIST* list = reinterpret_cast<const CANDIDATELIST*>(buffer.data());

			if (ImmGetCandidateListW(himc, 0, reinterpret_cast<CANDIDATELIST*>(buffer.data()), size) == size && list->dwCount > 0)
			{
				const DWORD pageSize  = list->dwPageSize ? list->dwPageSize : DEFAULT_PAGE_SIZE;
				const DWORD pageStart = list->dwPageStart;
				const DWORD pageEnd   = (std::min)(pageStart + pageSize, list->dwCount);

				for (DWORD i = pageStart; i < pageEnd; i++)
				{
					const DWORD offset = list->dwOffset[i];
					if (offset >= size) { aCandidates.Items.emplace_back(); continue; }

					const wchar_t* text = reinterpret_cast<const wchar_t*>(buffer.data() + offset);
					const size_t   max  = (size - offset) / sizeof(wchar_t);
					aCandidates.Items.push_back(Core::Str::ToString(std::wstring(text, wcsnlen(text, max))));
				}

				aCandidates.Selected = list->dwSelection >= pageStart && list->dwSelection < pageEnd
					? static_cast<int>(list->dwSelection - pageStart)
					: -1;
			}
		}

		ImmReleaseContext(aWindow, himc);

		return !aCandidates.Items.empty();
	}

	ImeCandidates_t QueryImeCandidates(HWND aWindow)
	{
		ImeCandidates_t candidates{};

		if (QueryTsfCandidates(candidates)) { return candidates; }

		candidates = {};
		QueryImmCandidates(aWindow, candidates);

		return candidates;
	}

	void RenderImeCandidates(const ImeCandidates_t& aCandidates, const ImVec2& aLineTop)
	{
		if (aCandidates.Items.empty()) { return; }

		const ImGuiStyle& style = ImGui::GetStyle();

		ImGui::SetNextWindowPos(ImVec2(aLineTop.x, aLineTop.y + ImGui::GetFontSize() + style.ItemSpacing.y));

		/* Tooltip keeps it above every other window without taking focus from the active text field. */
		constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_Tooltip | ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
			ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;

		if (ImGui::Begin("##ImeCandidates", nullptr, flags))
		{
			for (size_t i = 0; i < aCandidates.Items.size(); i++)
			{
				if (i > 0) { ImGui::SameLine(); }

				const std::string label = std::to_string(i + 1) + " " + aCandidates.Items[i];
				ImGui::Selectable(label.c_str(), static_cast<int>(i) == aCandidates.Selected, ImGuiSelectableFlags_None, ImGui::CalcTextSize(label.c_str()));
			}
		}
		ImGui::End();
	}
}
