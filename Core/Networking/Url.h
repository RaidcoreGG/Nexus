///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  Url.h
/// Description  :  URL parsing helpers.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <string>

#include "Core/Basics/Str.h"

///----------------------------------------------------------------------------------------------------
/// Raidcore::Core::Url Namespace
///----------------------------------------------------------------------------------------------------
namespace Raidcore::Core::Url
{
	///----------------------------------------------------------------------------------------------------
	/// UsingHTTPS:
	/// 	Returns true if the URL uses HTTPS.
	///----------------------------------------------------------------------------------------------------
	inline bool UsingHTTPS(const std::string& aUrl)
	{
		return aUrl.find("https://") != std::string::npos;
	}

	///----------------------------------------------------------------------------------------------------
	/// GetHostOffset:
	/// 	Returns the offset past the protocol, or 0 if there is none.
	///----------------------------------------------------------------------------------------------------
	inline size_t GetHostOffset(const std::string& aUrl)
	{
		size_t httpIdx  = aUrl.find("http://");
		size_t httpsIdx = aUrl.find("https://");

		size_t off = 0;
		if (httpIdx != std::string::npos)
		{
			off = httpIdx + 7;
		}
		if (httpsIdx != std::string::npos)
		{
			off = httpsIdx + 8;
		}

		return off;
	}

	///----------------------------------------------------------------------------------------------------
	/// GetHost:
	/// 	Returns the lowercase host of a URL without port, e.g. "example.com".
	/// 	Returns an empty string if the URL has no protocol.
	///----------------------------------------------------------------------------------------------------
	inline std::string GetHost(const std::string& aUrl)
	{
		size_t off = GetHostOffset(aUrl);
		if (off == 0)
		{
			return "";
		}

		size_t end = aUrl.find_first_of("/:?#", off);
		return Str::ToLower(aUrl.substr(off, end == std::string::npos ? std::string::npos : end - off));
	}

	///----------------------------------------------------------------------------------------------------
	/// GetBase:
	/// 	Returns the protocol and host of a URL, e.g. "https://example.com".
	///----------------------------------------------------------------------------------------------------
	inline std::string GetBase(const std::string& aUrl)
	{
		size_t idx = aUrl.find('/', GetHostOffset(aUrl));
		if (idx == std::string::npos)
		{
			return aUrl;
		}

		return aUrl.substr(0, idx);
	}

	///----------------------------------------------------------------------------------------------------
	/// GetEndpoint:
	/// 	Returns the path of a URL without a trailing slash, e.g. "/foo/bar".
	///----------------------------------------------------------------------------------------------------
	inline std::string GetEndpoint(const std::string& aUrl)
	{
		size_t idx = aUrl.find('/', GetHostOffset(aUrl));
		if (idx == std::string::npos)
		{
			return aUrl;
		}

		std::string result = aUrl.substr(idx);

		if (result.ends_with('/'))
		{
			result.pop_back();
		}

		return result;
	}

	///----------------------------------------------------------------------------------------------------
	/// GetQuery:
	/// 	Combines an endpoint and parameters into a query, adding the leading "/" and "?" if missing.
	///----------------------------------------------------------------------------------------------------
	inline std::string GetQuery(const std::string& aEndpoint, const std::string& aParameters)
	{
		std::string query;

		if (!aEndpoint.starts_with('/'))
		{
			query.append("/");
		}
		query.append(aEndpoint);

		if (!aParameters.empty())
		{
			if (!aParameters.starts_with('?'))
			{
				query.append("?");
			}
			query.append(aParameters);
		}

		return query;
	}

	///----------------------------------------------------------------------------------------------------
	/// GetFilename:
	/// 	Returns the last path segment of a URL without its extension.
	/// 	A segment without an extension is normalized instead.
	///----------------------------------------------------------------------------------------------------
	inline std::string GetFilename(const std::string& aUrl)
	{
		std::string filename = aUrl.substr(aUrl.find_last_of('/') + 1);
		size_t extPos = filename.find_last_of('.');
		if (extPos != std::string::npos)
		{
			return filename.substr(0, extPos);
		}

		return Str::Normalize(filename);
	}
}
