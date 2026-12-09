///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  SnowflakeMgr.h
/// Description  :  Contains the logic for winter flair.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <unordered_map>
#include <vector>

#include "imgui/imgui.h"

#include "Engine/Graphics/Textures/TxTexture.h"

namespace Raidcore::Engine::Graphics
{
	class CTextureLoader;
}

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// Snowflake_t Struct
	///----------------------------------------------------------------------------------------------------
	struct Snowflake_t
	{
		Engine::Graphics::Texture_t* Atlas;
		ImVec2     UV0;
		ImVec2     UV1;
		float    Size;
		float    X;
		float    Y;

		float    FallDuration;

		/* Sway: left to right motion */
		bool     Sway;
		float    SwayDuration;
		float    SwayOffset;
		float    SwayStart;
		float    SwayEnd;

		/* Tilt: slight shake */
		bool     Tilt;
		float    TiltDuration;
		float    Angle;
		float    AngleStart;
		float    AngleEnd;
	};

	///----------------------------------------------------------------------------------------------------
	/// CSnowflakeMgr Class
	///----------------------------------------------------------------------------------------------------
	class CSnowflakeMgr
	{
		public:
		CSnowflakeMgr(Engine::Graphics::CTextureLoader* aTextureService);

		void Update();

		private:
		Engine::Graphics::CTextureLoader* TextureService = nullptr;
		bool  IsFestive = false;
		float SnowRatio = 0.f; /* Share of snowflakes, the rest are leaves. */

		std::unordered_map<ImGuiID, std::vector<Snowflake_t>> Snowflakes;
	};
}
