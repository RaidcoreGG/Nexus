///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  CtlLinkText.cpp
/// Description  :  Wrapped text with inline links.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "CtlLinkText.h"

#include <vector>

#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"

namespace Raidcore::UI
{
	struct LinkSpan_t
	{
		std::string Text;
		std::string Url;
	};

	static std::vector<LinkSpan_t> ParseLinks(const std::string& aText)
	{
		std::vector<LinkSpan_t> spans;
		std::string             plain;

		size_t pos = 0;

		while (pos < aText.size())
		{
			size_t open = aText.find('[', pos);

			if (open == std::string::npos)
			{
				plain += aText.substr(pos);
				break;
			}

			size_t close = aText.find(']', open);
			size_t end   = std::string::npos;

			if (close != std::string::npos && close + 1 < aText.size() && aText[close + 1] == '(')
			{
				end = aText.find(')', close);
			}

			/* Not a link, keep the bracket as text. */
			if (end == std::string::npos)
			{
				plain += aText.substr(pos, open + 1 - pos);
				pos = open + 1;
				continue;
			}

			plain += aText.substr(pos, open - pos);

			if (!plain.empty())
			{
				spans.push_back({ plain, "" });
				plain.clear();
			}

			spans.push_back({ aText.substr(open + 1, close - open - 1), aText.substr(close + 2, end - close - 2) });
			pos = end + 1;
		}

		if (!plain.empty())
		{
			spans.push_back({ plain, "" });
		}

		return spans;
	}

	std::string LinkTextWrapped(const char* aText, float aWrapWidth, ImU32 aColor, ImU32 aOutlineColor)
	{
		std::string clicked;

		if (!aText) { return clicked; }

		float spaceWidth = ImGui::CalcTextSize(" ").x;
		float wrapX      = ImGui::GetCursorScreenPos().x + aWrapWidth;

		bool isFirst      = true;
		bool hasSpace     = false;
		bool forceNewLine = false;

		/* The previous word, so a link's underline also spans the spaces between its words. */
		size_t spanIndex    = 0;
		size_t lastLinkSpan = SIZE_MAX;
		ImVec2 lastMax      = ImVec2(0.f, 0.f);

		ImGui::PushStyleColor(ImGuiCol_Text, aColor);
		ImGui::BeginGroup();

		auto emitWord = [&](const std::string& aWord, const std::string& aUrl)
		{
			float gap   = hasSpace ? spaceWidth : 0.f;
			float width = ImGui::CalcTextSize(aWord.c_str()).x;

			if (!isFirst && !forceNewLine)
			{
				float lastEnd = ImGui::GetItemRectMax().x;

				/* Words that continue a word across a link boundary stay attached. */
				if (!hasSpace || lastEnd + gap + width <= wrapX)
				{
					ImGui::SameLine(0.f, gap);
				}
			}

			if (aOutlineColor)
			{
				/* Drawn before the word, so the word itself stays on top. Matches the text position of TextEx. */
				ImGuiWindow* wnd = ImGui::GetCurrentWindow();
				ImVec2       pos = ImVec2(wnd->DC.CursorPos.x, wnd->DC.CursorPos.y + wnd->DC.CurrLineTextBaseOffset);

				for (int y = -1; y <= 1; y++)
				{
					for (int x = -1; x <= 1; x++)
					{
						if (x == 0 && y == 0) { continue; }

						wnd->DrawList->AddText(ImVec2(pos.x + x, pos.y + y), aOutlineColor, aWord.c_str());
					}
				}
			}

			ImGui::TextUnformatted(aWord.c_str());

			if (!aUrl.empty())
			{
				ImVec2 min = ImGui::GetItemRectMin();
				ImVec2 max = ImGui::GetItemRectMax();

				float underlineX = lastLinkSpan == spanIndex && lastMax.y == max.y ? lastMax.x : min.x;

				if (aOutlineColor)
				{
					ImGui::GetWindowDrawList()->AddLine(ImVec2(underlineX - 1.f, max.y - 1.f), ImVec2(max.x + 1.f, max.y - 1.f), aOutlineColor, 3.f);
				}

				ImGui::GetWindowDrawList()->AddLine(ImVec2(underlineX, max.y - 1.f), ImVec2(max.x, max.y - 1.f), aColor);

				/* By rect, so the space before the word belongs to the link as well. */
				bool isHovered = ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(ImVec2(underlineX, min.y), max);

				if (isHovered)
				{
					ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
					ImGui::SetTooltip("%s", aUrl.c_str());

					if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
					{
						clicked = aUrl;
					}
				}
			}

			lastLinkSpan = aUrl.empty() ? SIZE_MAX : spanIndex;
			lastMax      = ImGui::GetItemRectMax();

			isFirst      = false;
			hasSpace     = false;
			forceNewLine = false;
		};

		for (const LinkSpan_t& span : ParseLinks(aText))
		{
			std::string word;

			for (char c : span.Text)
			{
				if (c == ' ' || c == '\n')
				{
					if (!word.empty())
					{
						emitWord(word, span.Url);
						word.clear();
					}

					if (c == '\n') { forceNewLine = true; }
					else           { hasSpace = true; }

					continue;
				}

				word += c;
			}

			if (!word.empty())
			{
				emitWord(word, span.Url);
			}

			spanIndex++;
		}

		ImGui::EndGroup();
		ImGui::PopStyleColor();

		return clicked;
	}
}
