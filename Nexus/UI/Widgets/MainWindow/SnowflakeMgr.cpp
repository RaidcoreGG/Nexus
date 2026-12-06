///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  SnowflakeMgr.cpp
/// Description  :  Contains the logic for winter flair.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#include "SnowflakeMgr.h"

#include <algorithm>
#include <cstdlib>

#include "imgui/imgui_extensions.h"
#include "imgui/imgui_internal.h"

#include "Host/GW2/Context.h"
#include "UI/ImAnimate/ImAnimate.h"
#include "Core/Platform/Common/Time.h"
#include "Resources/Resources.h"
#include "UI/UiContext.h"

namespace Raidcore::UI
{
	CSnowflakeMgr::CSnowflakeMgr()
	{
		/* Leaves in October, snow in December, and November turns from one into the other day by day. */
		switch (Core::Time::GetMonth())
		{
			case 10: { this->IsFestive = true; this->SnowRatio = 0.f; break; }
			case 11: { this->IsFestive = true; this->SnowRatio = (std::min)(Core::Time::GetDay() / 30.f, 1.f); break; }
			case 12: { this->IsFestive = true; this->SnowRatio = 1.f; break; }
			default: break;
		}
	}

	ImVec2 Rotate(const ImVec2& aPoint, float aCosA, float aSinA)
	{
		return ImVec2(aPoint.x * aCosA - aPoint.y * aSinA, aPoint.x * aSinA + aPoint.y * aCosA);
	}

	void ImageRotated(ImTextureID aTexture, ImVec2 aOrigin, ImVec2 aSize, float aAngle, ImVec2 aUV0, ImVec2 aUV1)
	{
		ImDrawList* drawList = ImGui::GetWindowDrawList();

		aAngle *= 3.14159f / 180.0f;

		float cosA = cosf(aAngle);
		float sinA = sinf(aAngle);

		ImVec2 pos[4] =
		{
			aOrigin + Rotate(ImVec2(-aSize.x * 0.5f, -aSize.y * 0.5f), cosA, sinA),
			aOrigin + Rotate(ImVec2(+aSize.x * 0.5f, -aSize.y * 0.5f), cosA, sinA),
			aOrigin + Rotate(ImVec2(+aSize.x * 0.5f, +aSize.y * 0.5f), cosA, sinA),
			aOrigin + Rotate(ImVec2(-aSize.x * 0.5f, +aSize.y * 0.5f), cosA, sinA)
		};

		drawList->AddImageQuad(
			aTexture,
			pos[0], pos[1], pos[2], pos[3],
			aUV0, ImVec2(aUV1.x, aUV0.y), aUV1, ImVec2(aUV0.x, aUV1.y),
			(ImColor)ImVec4(1.f, 1.f, 1.f, 0.7f)
		);
	}

	void CSnowflakeMgr::Update()
	{
		if (!this->IsFestive) { return; }

		static UI::CQuickAccess* qactx = GW2::CContext::GetContext()->GetUIContext()->GetQuickAccess();

		if (qactx->DisableFestiveFlair.Get()) { return; }

		ImGuiContext* imctx = ImGui::GetCurrentContext();

		if (!imctx->CurrentWindow) { return; }

		static Engine::Graphics::CTextureLoader* texapi = GW2::CContext::GetContext()->GetTextureService();

		Engine::Graphics::Texture_t* snow   = this->SnowRatio > 0.f ? texapi->GetOrCreate("SEASONAL_SNOWFLAKES", Resources::IconSnowflakes) : nullptr;
		Engine::Graphics::Texture_t* leaves = this->SnowRatio < 1.f ? texapi->GetOrCreate("SEASONAL_LEAVES", Resources::IconLeaves) : nullptr;

		/* Loaded asynchronously, nothing to draw until the needed atlases are there. */
		if ((this->SnowRatio > 0.f && !snow) || (this->SnowRatio < 1.f && !leaves)) { return; }

		std::vector<Snowflake_t>& snowflakes = this->Snowflakes[imctx->CurrentWindow->ID];

		ImVec2 wndSize = imctx->CurrentWindow->Size;
		ImVec2 wndPos = imctx->CurrentWindow->Pos;

		/* density logic */
		int amtSnowflakes = static_cast<int>(wndSize.x / ImGui::GetFontSize() * 0.5f);

		if (snowflakes.size() != amtSnowflakes)
		{
			std::srand(static_cast<int>(std::time(nullptr)));

			snowflakes.clear();

			while (snowflakes.size() < amtSnowflakes)
			{
				/* Only one atlas is loaded at a ratio of 0 or 1, and rand() can reach RAND_MAX. */
				Engine::Graphics::Texture_t* atlas = !leaves ? snow : !snow ? leaves : (static_cast<float>(std::rand()) / RAND_MAX) < this->SnowRatio ? snow : leaves;

				/* The atlas is a strip of square variants. */
				int   cells = (std::max)(1, static_cast<int>(atlas->Width / (std::max)(atlas->Height, 1u)));
				int   cell  = std::rand() % cells;
				float cellW = 1.f / cells;

				snowflakes.push_back(Snowflake_t{
					atlas,
					ImVec2(cell * cellW, 0.f),
					ImVec2((cell + 1) * cellW, 1.f),
					(float)((ImGui::GetFontSize() / 2) + (std::rand() % (int)ImGui::GetFontSize())), // Size
					(float)(std::rand() % (int)wndSize.x), //X
					(float)(std::rand() % (int)wndSize.y), //Y

					(float)(10000 + (std::rand() % 10000)), // FallDuration

					std::rand() % 10 > 5, // swaydir
					(float)(2000 + (std::rand() % 1000)), //SwayDuration;
					0,
					(float)(-1 * ( 10 + (std::rand() % 90))), //SwayStart;
					(float)(1 * (10 + (std::rand() % 90))), //SwayEnd;

					std::rand() % 10 > 5, // tiltdir
					(float)(1000 + (std::rand() % 1000)), //TiltDuration;
					180, // Angle
					(float)(120 + (std::rand() % 30)), //AngleStart;
					(float)(210 + (std::rand() % 30)) //AngleEnd;
				});
			}
		}

		/* rendering logic */
		for (Snowflake_t& sf : snowflakes)
		{
			float angleFixed = sf.Angle - 180;

			if (angleFixed < 0) angleFixed += 360;

			ImageRotated(sf.Atlas->Resource, ImVec2(wndPos.x + sf.X + sf.SwayOffset, wndPos.y + sf.Y), ImVec2(sf.Size, sf.Size), angleFixed, sf.UV0, sf.UV1);

			ImGui::Animate(-sf.Size, wndSize.y + sf.Size, sf.FallDuration, &sf.Y, ImAnimate::ECurve::Linear);

			if (sf.Tilt)
			{
				ImGui::Animate(sf.AngleStart, sf.AngleEnd, sf.TiltDuration, &sf.Angle, ImAnimate::ECurve::InOutQuad);

				if (sf.Angle == sf.AngleEnd) { sf.Tilt = false; }
			}
			else
			{
				ImGui::Animate(sf.AngleEnd, sf.AngleStart, sf.TiltDuration, &sf.Angle, ImAnimate::ECurve::InOutQuad);

				if (sf.Angle == sf.AngleStart) { sf.Tilt = true; }
			}

			if (sf.Sway)
			{
				ImGui::Animate(sf.SwayStart, sf.SwayEnd, sf.SwayDuration, &sf.SwayOffset, ImAnimate::ECurve::InOutQuad);

				if (sf.SwayOffset == sf.SwayEnd) { sf.Sway = false; }
			}
			else
			{
				ImGui::Animate(sf.SwayEnd, sf.SwayStart, sf.SwayDuration, &sf.SwayOffset, ImAnimate::ECurve::InOutQuad);

				if (sf.SwayOffset == sf.SwayStart) { sf.Sway = true; }
			}

			if (sf.Y == wndSize.y + sf.Size)
			{
				sf.Y = -sf.Size;
			}
		}
	}
}
