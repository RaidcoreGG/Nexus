///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Log.cpp
/// Description  :  Contains the content of the log window.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Log.h"

#include <algorithm>
#include <regex>

#include "imgui/FontAwesome/IconsFontAwesome7.h"
#include "imgui/imgui_extensions.h"
#include "imgui/imgui_internal.h"

#include "Core/Basics/Str.h"
#include "Core/Logging/LogApi.h"
#include "Core/Logging/LogConst.h"

#include "UI/Controls/CtlSideNav.h"

namespace Raidcore::UI
{
	/* Height of a message as the word wrap below lays it out. Rows out of view reserve exactly this, so the
	   content height does not change as rows scroll in and out, which made the pinned-to-bottom view jump. */
	float CLogPage::CalcMessageHeight(const DisplayLogEntry_t* aMessage, float aWrapWidth, float aLineHeight)
	{
		float x = 0;
		int lines = 1;

		for (const MessagePart_t& msgPart : aMessage->Parts)
		{
			switch (msgPart.Type)
			{
				case EMessagePartType::Text:
				{
					float currWidth = ImGui::CalcTextSize(msgPart.Text.c_str()).x;

					if (x + currWidth > aWrapWidth)
					{
						x = 0;
						lines++;
					}

					x += currWidth;
					break;
				}
				case EMessagePartType::LineBreak:
				{
					x = 0;
					lines++;
					break;
				}
				default: break;
			}
		}

		return lines * aLineHeight;
	}

	CLogPage::CLogPage()
	{
		this->SetLogLevel(Core::ELogLevel::ALL);

		this->Title     = Lang::Nav::Log;
		this->IconGlyph = ICON_FA_SCROLL;

		Core::CLogApi::Get()->Register(this);
	}

	CLogPage::~CLogPage()
	{
		Core::CLogApi::Get()->Deregister(this);

		for (DisplayLogEntry_t* entry : this->LogEntries)
		{
			delete entry;
		}
	}

	void CLogPage::Render()
	{
		ImGui::AlignTextToFramePadding();
		ImGui::TextUnformatted(Lang::Log::ShownMessages.Text());
		ImGui::SameLine();

		ImGui::SetNextItemWidth(ImGui::CalcTextSize("######").x);
		if (ImGui::InputScalar("##Filter_MaxMessages", ImGuiDataType_S32, &this->MaxShownCount))
		{
			this->MaxShownCount = abs(this->MaxShownCount);
			if (this->MaxShownCount > 99999)
			{
				this->MaxShownCount = 99999;
			}
		}
		ImGui::TooltipGeneric(Lang::Log::ShownMessagesHint.Text());

		ImGui::AlignTextToFramePadding();
		ImGui::SameLine();
		ImGui::TextUnformatted(Lang::Log::Level.Text());
		ImGui::SameLine();
		ImGui::SetNextItemWidth(ImGui::CalcTextSize("##########").x);

		static constexpr std::pair<Core::ELogLevel, UI::CText> s_Levels[] = {
			{ Core::ELogLevel::CRITICAL, Lang::Log::LevelCritical },
			{ Core::ELogLevel::WARNING,  Lang::Log::LevelWarning  },
			{ Core::ELogLevel::INFO,     Lang::Log::LevelInfo     },
			{ Core::ELogLevel::DEBUG,    Lang::Log::LevelDebug    },
			{ Core::ELogLevel::TRACE,    Lang::Log::LevelTrace    },
			{ Core::ELogLevel::ALL,      Lang::Log::LevelAll      }
		};

		const char* levelPreview = Lang::Log::LevelAll.Text();

		for (const auto& [level, text] : s_Levels)
		{
			if (level == this->FilterLevel)
			{
				levelPreview = text.Text();
			}
		}

		if (ImGui::BeginCombo("##Filter_LogLevel", levelPreview))
		{
			for (const auto& [level, text] : s_Levels)
			{
				if (ImGui::Selectable(text.Text(), level == this->FilterLevel))
				{
					this->FilterLevel = level;
				}
			}

			ImGui::EndCombo();
		}

		ImGui::SameLine();
		ImGui::Checkbox(Lang::Log::SelectedLevelOnly.Text(), &this->SelectedLevelOnly);
		ImGui::TooltipGeneric(Lang::Log::SelectedLevelOnlyHint.Text());

		ImGuiStyle& style = ImGui::GetStyle();

		std::vector<std::string> activeChannels;

		static int amtShown = 0;
		static float widthChannels = 0.f;

		float navWidth    = ImGui::GetFontSize() * 12.f;
		float calcChWidth = 0.f;

		ImGui::Separator();

		if (ImGui::BeginChild("Channels", ImVec2((std::max)(navWidth, widthChannels), 0.f), false, ImGuiWindowFlags_NoBackground))
		{
			SideNavHeader(Lang::Log::Channels.Text());

			const std::lock_guard<std::mutex> lock(Mutex);
			for (size_t i = 0; i < this->Channels.size(); i++)
			{
				LogChannel_t& ch = this->Channels[i];

				calcChWidth = (std::max)(calcChWidth, ImGui::CalcTextSize(ch.Name.c_str()).x);

				if (ch.IsSelected)
				{
					activeChannels.push_back(ch.Name);
				}

				ImGui::PushID(ch.Name.c_str());
				if (SideNavItem(nullptr, ch.Name.c_str(), ch.IsSelected))
				{
					ch.IsSelected = !ch.IsSelected;
				}
				ImGui::PopID();
			}

			SideNavHeader((std::to_string(amtShown) + " / " + std::to_string(this->LogEntries.size())).c_str());
		}
		ImGui::EndChild();

		widthChannels = calcChWidth + style.FramePadding.x * 4.f + style.ScrollbarSize;

		ImGui::SameLine();
		ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
		ImGui::SameLine();

		amtShown = 0;

		{
			/* The scrollbar is always there: one that comes and goes changes the wrap width, rewraps every
			   message, changes the content height and toggles the scrollbar again. */
			ImGui::BeginChild("Messages", ImVec2(.0f, .0f), false, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_AlwaysVerticalScrollbar);

			float maxHeight = ImGui::GetWindowHeight();

			ImDrawList* dl = ImGui::GetWindowDrawList();

			const std::lock_guard<std::mutex> lock(Mutex);
			{
				std::vector<DisplayLogEntry_t*> displayedEntries;
				for (size_t i = 0; i < LogEntries.size(); i++)
				{
					DisplayLogEntry_t* msg = LogEntries[i];

					/* Filter level set. */
					if (this->FilterLevel != Core::ELogLevel::ALL)
					{
						if (this->SelectedLevelOnly)
						{
							if (msg->Entry->Level != this->FilterLevel)
							{
								continue;
							}
						}
						else
						{
							if (msg->Entry->Level > this->FilterLevel)
							{
								continue;
							}
						}
					}

					/* additional channel filtering */
					if (activeChannels.size() == 0)
					{
						/* no channels filtered for */
						displayedEntries.push_back(msg);
					}
					else if (std::find(activeChannels.begin(), activeChannels.end(), msg->Entry->Channel) != activeChannels.end())
					{
						/* matching one of the active channels */
						displayedEntries.push_back(msg);
					}
				}

				size_t start = 0;

				/* Start Index */
				if (this->MaxShownCount > 0 && displayedEntries.size() > this->MaxShownCount)
				{
					start = displayedEntries.size() - this->MaxShownCount;
				}

				if (ImGui::BeginTable("##LogMessages", 4, ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit))
				{
					for (size_t i = start; i < displayedEntries.size(); i++)
					{
						DisplayLogEntry_t* msg = displayedEntries[i];

						amtShown++;

						const char* level;
						ImColor levelColor;
						switch (msg->Entry->Level)
						{
							case Core::ELogLevel::CRITICAL:   level = "[CRITICAL]";   levelColor = IM_COL32(255, 0, 0, 255);     break;
							case Core::ELogLevel::WARNING:    level = "[WARNING]";    levelColor = IM_COL32(255, 255, 0, 255);   break;
							case Core::ELogLevel::INFO:       level = "[INFO]";       levelColor = IM_COL32(0, 255, 0, 255);     break;
							case Core::ELogLevel::DEBUG:      level = "[DEBUG]";      levelColor = IM_COL32(0, 148, 255, 255);   break;

							default:                    level = "[TRACE]";      levelColor = IM_COL32(220, 220, 220, 255); break;
						}

						ImVec2 rowPos = ImGui::GetCursorPos();

						ImGui::TableNextRow();

						/* time */
						ImGui::TableSetColumnIndex(0);
						ImGui::TextColored(levelColor, Core::TimestampStr(msg->Entry, false, true).c_str());

						/* channel */
						ImGui::TableSetColumnIndex(1);
						ImGui::TextColored(levelColor, msg->Entry->Channel.c_str());

						/* level */
						ImGui::TableSetColumnIndex(2);
						ImGui::TextColored(levelColor, level);

						ImGui::TableSetColumnIndex(3);
						float wrapWidth = ImGui::GetWindowContentRegionWidth() - ImGui::GetCursorPosX() - ImGui::GetStyle().CellPadding.x - (style.ItemSpacing.x * 2);
						float lineHeight = ImGui::GetTextLineHeight();
						float msgHeight = CalcMessageHeight(msg, wrapWidth, lineHeight);

						/*  above visible space                        || under visible space */
						if (rowPos.y < ImGui::GetScrollY() - msgHeight || rowPos.y > ImGui::GetScrollY() + maxHeight)
						{
							ImGui::Dummy(ImVec2(wrapWidth, msgHeight));
							continue;
						}

						/* message */
						ImVec2 posInitial = ImGui::GetCursorPos();

						ImGuiWindow* wnd = ImGui::GetCurrentWindow();

						dl->AddRectFilled(
							ImVec2(ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y),
							ImVec2(ImGui::GetCursorScreenPos().x + style.ItemSpacing.x, ImGui::GetCursorScreenPos().y + msgHeight),
							levelColor,
							style.FrameRounding
						);

						posInitial.x += style.ItemSpacing.x * 2;

						ImVec2 pos = posInitial;

						int colStack = 0;

						for (MessagePart_t& msgPart : msg->Parts)
						{
							switch (msgPart.Type)
							{
								case EMessagePartType::Text:
								{
									float currWidth = ImGui::CalcTextSize(msgPart.Text.c_str()).x;

									if (pos.x - posInitial.x + currWidth > wrapWidth)
									{
										pos.x = posInitial.x;
										pos.y += lineHeight;
									}

									ImGui::SetCursorPos(pos);
									ImGui::TextUnformatted(msgPart.Text.c_str());
									pos.x += currWidth;
									break;
								}
								case EMessagePartType::ColorPush:
								{
									ImGui::PushStyleColor(ImGuiCol_Text, msgPart.Color);
									colStack++;
									break;
								}
								case EMessagePartType::ColorPop:
								{
									if (colStack > 0)
									{
										ImGui::PopStyleColor();
										colStack--;
									}
									break;
								}
								case EMessagePartType::LineBreak:
								{
									pos.x = posInitial.x;
									pos.y += lineHeight;
									break;
								}
							}
						}

						// cleanup
						while (colStack > 0)
						{
							ImGui::PopStyleColor();
							colStack--;
						}
					}

					ImGui::EndTable();
				}
			}

			if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
			{
				ImGui::SetScrollHereY(1.0f);
			}

			ImGui::EndChild();
		}
	}

	void CLogPage::MsgProc(const Core::LogMsg_t* aLogEntry)
	{
		const std::lock_guard<std::mutex> lock(Mutex);

		if (std::find_if(this->Channels.begin(), this->Channels.end(), [aLogEntry](LogChannel_t& channel){ return channel.Name == aLogEntry->Channel;}) == this->Channels.end())
		{
			auto it = std::upper_bound(this->Channels.begin(), this->Channels.end(), aLogEntry->Channel, [](const std::string& aName, const LogChannel_t& aChannel)
			{
				return Core::Str::ToLower(aName) < Core::Str::ToLower(aChannel.Name);
			});
			this->Channels.insert(it, LogChannel_t{ false, aLogEntry->Channel });
		}

		DisplayLogEntry_t* displayMsg = nullptr;

		if (aLogEntry->RepeatCount > 1)
		{
			displayMsg = this->LogEntries[this->LogEntries.size() - 1];
			displayMsg->Parts.clear();
		}
		else
		{
			displayMsg = new DisplayLogEntry_t();
			displayMsg->Entry = aLogEntry;
		}

		if (displayMsg->Entry->RepeatCount > 1)
		{
			MessagePart_t msgPart{};
			msgPart.Type = EMessagePartType::Text;
			msgPart.Text = "(" + std::to_string(displayMsg->Entry->RepeatCount) + ")";
			displayMsg->Parts.push_back(msgPart);
			MessagePart_t msgSpace{};
			msgSpace.Type = EMessagePartType::Text;
			msgSpace.Text = " ";
			displayMsg->Parts.push_back(msgSpace);
		}

		size_t idxLastWordStart = 0;
		for (size_t i = 0; i < aLogEntry->Message.size(); i++)
		{
			size_t remainingLength = aLogEntry->Message.size() - i - 1; // helper to quickly check against possibility of a tag existing

			if (aLogEntry->Message[i] == ' ')
			{
				MessagePart_t msgPart{};
				msgPart.Type = EMessagePartType::Text;
				msgPart.Text = aLogEntry->Message.substr(idxLastWordStart, i - idxLastWordStart);
				displayMsg->Parts.push_back(msgPart);

				MessagePart_t msgSpace{};
				msgSpace.Type = EMessagePartType::Text;
				msgSpace.Text = " ";
				displayMsg->Parts.push_back(msgSpace);

				idxLastWordStart = i + 1;
			}
			else if (aLogEntry->Message[i] == '\n')
			{
				MessagePart_t msgPartPre{};
				msgPartPre.Type = EMessagePartType::Text;
				msgPartPre.Text = aLogEntry->Message.substr(idxLastWordStart, i - idxLastWordStart);
				displayMsg->Parts.push_back(msgPartPre);

				MessagePart_t msgPart{};
				msgPart.Type = EMessagePartType::LineBreak;
				displayMsg->Parts.push_back(msgPart);

				idxLastWordStart = i + 1;
			}
			// magic number 10 because a string like "<c=#123456>" is 11 chars long
			else if (remainingLength >= 10 &&
					aLogEntry->Message[i] == '<' &&
					aLogEntry->Message[i + 1] == 'c' &&
					aLogEntry->Message[i + 2] == '=' &&
					aLogEntry->Message[i + 3] == '#' &&
					aLogEntry->Message[i + 10] == '>')
			{
				std::string hexCol = aLogEntry->Message.substr(i + 4, 6);

				if (std::regex_match(hexCol, std::regex("[0-9a-fA-F]{6}")))
				{
					ImVec4 col = ImGui::HEXtoIV4(hexCol.c_str());

					MessagePart_t msgPartPre{};
					msgPartPre.Type = EMessagePartType::Text;
					msgPartPre.Text = aLogEntry->Message.substr(idxLastWordStart, i - idxLastWordStart);
					displayMsg->Parts.push_back(msgPartPre);

					MessagePart_t msgPart{};
					msgPart.Type = EMessagePartType::ColorPush;
					msgPart.Color = col;
					displayMsg->Parts.push_back(msgPart);

					i += 10; // 10, because 1 will be auto-incremented -> 11 skipped
					idxLastWordStart = i + 1;
				}
			}
			// magic number 3 because a string like "</c>" is 4 chars long
			else if (remainingLength >= 3 &&
					 aLogEntry->Message[i] == '<' &&
					 aLogEntry->Message[i + 1] == '/' &&
					 aLogEntry->Message[i + 2] == 'c' &&
					 aLogEntry->Message[i + 3] == '>')
			{
				MessagePart_t msgPartPre{};
				msgPartPre.Type = EMessagePartType::Text;
				msgPartPre.Text = aLogEntry->Message.substr(idxLastWordStart, i - idxLastWordStart);
				displayMsg->Parts.push_back(msgPartPre);

				MessagePart_t msgPart{};
				msgPart.Type = EMessagePartType::ColorPop;
				displayMsg->Parts.push_back(msgPart);

				i += 3; // 3, because 1 will be auto-incremented -> 4 skipped
				idxLastWordStart = i + 1;
			}
			else if (i == aLogEntry->Message.size() - 1)
			{
				MessagePart_t msgPart{};
				msgPart.Type = EMessagePartType::Text;
				msgPart.Text = aLogEntry->Message.substr(idxLastWordStart, i - idxLastWordStart + 1); // +1 because this char is included
				displayMsg->Parts.push_back(msgPart);
			}
		}

		if (aLogEntry->RepeatCount == 1)
		{
			this->LogEntries.push_back(displayMsg);
		}
	}
}
