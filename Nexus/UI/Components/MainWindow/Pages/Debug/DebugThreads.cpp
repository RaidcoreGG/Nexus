///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  DebugThreads.cpp
/// Description  :  Contains the debug page's threads tab, a waterfall of each thread's time per owner.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "Debug.h"

#include "imgui/imgui.h"

#include "DebugCommon.h"

namespace Raidcore::UI
{
	constexpr float DEBUG_FRAME_REFERENCES[] = { 1000.0f / 60.0f, 1000.0f / 30.0f };

	void CDebugPage::RenderThreads()
	{
		const float lineHeight = ImGui::GetTextLineHeightWithSpacing();

		if (this->Frame)
		{
			TextHint("Frame time: slowest frame and average per %lld ms.", static_cast<long long>(Engine::Diagnostics::PROFILER_BUCKET.count()));
			RenderSeries("##Frame", *this->Frame, lineHeight * 4.0f, DEBUG_FRAME_REFERENCES);
		}

		TextHint(
			"What each thread's time is made of over the last %.0f s, by owner. On the render thread per frame and as a share of the frame, %s being the frame outside every marker; on other threads per second and as a share of one core.",
			this->WindowSeconds,
			DEBUG_GAME_OWNER
		);

		if (!ImGui::BeginChild("##Threads")) { ImGui::EndChild(); return; }

		for (const ThreadCost_t& thread : this->Threads)
		{
			ImGui::PushID(static_cast<int>(thread.ThreadId));

			const std::string threadName = FormatThread(thread.Thread, thread.ThreadId, thread.ThreadCount);

			const char* unit = thread.IsRender ? "" : "/s";

			/* Work off the render thread does not hold up a frame, so it is weighed against the time that passed. */
			const double scale = thread.IsRender ? thread.Total : 1000.0;

			char header[160];

			if (thread.IsRender)
			{
				snprintf(header, sizeof(header), "%s: %s per frame (%.0f fps)###Thread", threadName.c_str(), FormatDuration(thread.Total).c_str(), thread.Total > 0 ? 1000.0 / thread.Total : 0.0);
			}
			else
			{
				snprintf(header, sizeof(header), "%s: busy %s per second (%.1f %% of one core)###Thread", threadName.c_str(), FormatDuration(thread.Total).c_str(), thread.Total / 10.0);
			}

			if (ImGui::CollapsingHeader(header, ImGuiTreeNodeFlags_DefaultOpen)
				&& ImGui::BeginTable("##Waterfall", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingFixedFit))
			{
				ImGui::TableSetupColumn("Owner",     ImGuiTableColumnFlags_WidthFixed, lineHeight * 14.0f);
				ImGui::TableSetupColumn("Time",      ImGuiTableColumnFlags_WidthFixed, lineHeight * 5.0f);
				ImGui::TableSetupColumn(thread.IsRender ? "Of frame" : "Of a core", ImGuiTableColumnFlags_WidthFixed, lineHeight * 4.0f);
				ImGui::TableSetupColumn("Waterfall", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();

				double offset = 0;

				for (const OwnerShare_t& share : thread.Owners)
				{
					const bool  isGame = share.Owner == DEBUG_GAME_OWNER;
					const ImU32 color  = isGame ? ImGui::GetColorU32(ImGuiCol_TextDisabled) : GetOwnerColor(this->GetOwnerIndex(share.Owner));

					ImGui::TableNextRow();
					ImGui::TableNextColumn();

					ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanFullWidth;

					if (share.Markers.empty()) { flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen; }

					const bool isOpen = ImGui::TreeNodeEx(share.Owner.c_str(), flags);

					ImGui::TableNextColumn();
					TextDuration(share.Value, unit);

					ImGui::TableNextColumn();
					ImGui::Text("%.1f %%", scale > 0 ? share.Value / scale * 100.0 : 0.0);

					ImGui::TableNextColumn();
					RenderBar(offset, share.Value, scale, color);

					if (isOpen && !share.Markers.empty())
					{
						double markerOffset = offset;

						for (const MarkerShare_t& marker : share.Markers)
						{
							ImGui::TableNextRow();
							ImGui::TableNextColumn();
							ImGui::TreeNodeEx(marker.Stats->Path.c_str(), ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanFullWidth);

							ImGui::TableNextColumn();
							TextDuration(marker.Value, unit);

							ImGui::TableNextColumn();
							ImGui::Text("%.1f %%", scale > 0 ? marker.Value / scale * 100.0 : 0.0);

							ImGui::TableNextColumn();
							RenderBar(markerOffset, marker.Value, scale, color);

							markerOffset += marker.Value;
						}

						ImGui::TreePop();
					}

					offset += share.Value;
				}

				ImGui::EndTable();
			}

			ImGui::PopID();
		}

		ImGui::EndChild();
	}
}
