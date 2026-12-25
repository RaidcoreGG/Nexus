///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  HttpResponse.h
/// Description  :  Web request response definition.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>
#include <cstdint>

#pragma warning(push, 0)
#include "Services/Json/nlohmann/json.hpp"
#pragma warning(pop)
using json = nlohmann::json;

#include "HttpConst.h"

namespace Raidcore::Services
{
	///----------------------------------------------------------------------------------------------------
	/// HttpResponse_t Struct
	///----------------------------------------------------------------------------------------------------
	struct HttpResponse_t
	{
		long long   Time       = 0;
		uint32_t    StatusCode = 0;
		std::string Error;
		std::string Content;
		std::string ETag;
		long long   LastModified = 0; /* Unix timestamp, 0 if unknown. */
		//std::unordered_map<std::string, std::string> Headers;

		///----------------------------------------------------------------------------------------------------
		/// Status:
		/// 	Returns a status string of the response.
		///----------------------------------------------------------------------------------------------------
		inline std::string Status() const
		{
			return std::to_string(this->StatusCode) + " " + StatusCodeToMessage(this->StatusCode);
		}

		///----------------------------------------------------------------------------------------------------
		/// Success:
		/// 	Returns true if the request was successful.
		///----------------------------------------------------------------------------------------------------
		inline bool Success() const
		{
			return this->Error.empty();
		}

		///----------------------------------------------------------------------------------------------------
		/// ContentJSON:
		/// 	Attempts to parse the content to json.
		///----------------------------------------------------------------------------------------------------
		inline json ContentJSON() const
		{
			try
			{
				json j = json::parse(this->Content);
				return j;
			}
			catch(...) {}

			return json{};
		}
	};
}
