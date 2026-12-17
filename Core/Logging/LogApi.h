///----------------------------------------------------------------------------------------------------
/// Copyright (c) Raidcore.GG - All rights reserved.
///
/// Name         :  LogApi.h
/// Description  :  Provides logging functions and allows for custom logging implementations.
/// Authors      :  K. Bieniek
///----------------------------------------------------------------------------------------------------

#pragma once

#include <cstdarg>
#include <mutex>
#include <string>
#include <vector>

#include "LogBase.h"
#include "LogEnum.h"
#include "LogMsg.h"

namespace Raidcore::Core
{
	///----------------------------------------------------------------------------------------------------
	/// CLogApi Class
	///----------------------------------------------------------------------------------------------------
	class CLogApi
	{
		public:
		///----------------------------------------------------------------------------------------------------
		/// Get:
		/// 	Returns the instance, nullptr before its owner created it and after it was destroyed. Only for
		/// 	code its owner outlives; the Log* functions are safe from any thread at any time.
		///----------------------------------------------------------------------------------------------------
		static CLogApi* Get();

		///----------------------------------------------------------------------------------------------------
		/// ctor
		/// 	Becomes the instance Get and the Log* functions use. Only one may exist at a time.
		///----------------------------------------------------------------------------------------------------
		CLogApi();

		///----------------------------------------------------------------------------------------------------
		/// dtor
		/// 	Waits for the Log* calls in progress; later ones do nothing.
		///----------------------------------------------------------------------------------------------------
		~CLogApi();

		CLogApi(const CLogApi&)            = delete;
		CLogApi& operator=(const CLogApi&) = delete;

		///----------------------------------------------------------------------------------------------------
		/// Register:
		/// 	Registers a logger.
		///----------------------------------------------------------------------------------------------------
		void Register(ILogger* aLogger);

		///----------------------------------------------------------------------------------------------------
		/// Deregister:
		/// 	Deregisters a logger.
		///----------------------------------------------------------------------------------------------------
		void Deregister(ILogger* aLogger);

		///----------------------------------------------------------------------------------------------------
		/// Critical:
		/// 	Logs a message with level Critical.
		///----------------------------------------------------------------------------------------------------
		void Critical(const std::string& aChannel, const char* aFmt, ...);

		///----------------------------------------------------------------------------------------------------
		/// Warning:
		/// 	Logs a message with level Warning.
		///----------------------------------------------------------------------------------------------------
		void Warning(const std::string& aChannel, const char* aFmt, ...);

		///----------------------------------------------------------------------------------------------------
		/// Info:
		/// 	Logs a message with level Info.
		///----------------------------------------------------------------------------------------------------
		void Info(const std::string& aChannel, const char* aFmt, ...);

		///----------------------------------------------------------------------------------------------------
		/// Debug:
		/// 	Logs a message with level Debug.
		///----------------------------------------------------------------------------------------------------
		void Debug(const std::string& aChannel, const char* aFmt, ...);

		///----------------------------------------------------------------------------------------------------
		/// Trace:
		/// 	Logs a message with level Trace.
		///----------------------------------------------------------------------------------------------------
		void Trace(const std::string& aChannel, const char* aFmt, ...);

		///----------------------------------------------------------------------------------------------------
		/// Log:
		/// 	Logs a message to a specific channel.
		///----------------------------------------------------------------------------------------------------
		void Log(ELogLevel aLogLevel, std::string aChannel, const char* aFmt, ...);

		///----------------------------------------------------------------------------------------------------
		/// LogV:
		/// 	Logs a message to a specific channel with printf-style formatting.
		///----------------------------------------------------------------------------------------------------
		void LogV(ELogLevel aLogLevel, std::string aChannel, const char* aFmt, va_list aArgs);

		///----------------------------------------------------------------------------------------------------
		/// LogUnformatted:
		/// 	Logs an unformatted message to a specific channel.
		///----------------------------------------------------------------------------------------------------
		void LogUnformatted(ELogLevel aLogLevel, std::string aChannel, const char* aMsg);

		private:
		std::mutex             Mutex;
		std::vector<ILogger*>  Registry;
		std::vector<LogMsg_t*> Messages;
	};

	///----------------------------------------------------------------------------------------------------
	/// LogCritical:
	/// 	Logs a message with level Critical to the log api, if it exists.
	///----------------------------------------------------------------------------------------------------
	void LogCritical(const std::string& aChannel, const char* aFmt, ...);

	///----------------------------------------------------------------------------------------------------
	/// LogWarning:
	/// 	Logs a message with level Warning to the log api, if it exists.
	///----------------------------------------------------------------------------------------------------
	void LogWarning(const std::string& aChannel, const char* aFmt, ...);

	///----------------------------------------------------------------------------------------------------
	/// LogInfo:
	/// 	Logs a message with level Info to the log api, if it exists.
	///----------------------------------------------------------------------------------------------------
	void LogInfo(const std::string& aChannel, const char* aFmt, ...);

	///----------------------------------------------------------------------------------------------------
	/// LogDebug:
	/// 	Logs a message with level Debug to the log api, if it exists.
	///----------------------------------------------------------------------------------------------------
	void LogDebug(const std::string& aChannel, const char* aFmt, ...);

	///----------------------------------------------------------------------------------------------------
	/// LogTrace:
	/// 	Logs a message with level Trace to the log api, if it exists.
	///----------------------------------------------------------------------------------------------------
	void LogTrace(const std::string& aChannel, const char* aFmt, ...);
}
