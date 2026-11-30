///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  OptGeneral.h
/// Description  :  General page of the options: language and UI behaviour.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

namespace Raidcore::UI
{
	///----------------------------------------------------------------------------------------------------
	/// COptGeneralPage Class
	///----------------------------------------------------------------------------------------------------
	class COptGeneralPage
	{
		public:
		void Render();

		private:
		void RenderLanguage();
		void RenderModifiers();
	};
}
