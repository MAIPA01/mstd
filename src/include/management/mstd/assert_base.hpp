/*
 * mstd - Maipa's Standard Library
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/mstd/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 */

#pragma once
#ifndef _MSTD_ASSERT_BASE_HPP_
#define _MSTD_ASSERT_BASE_HPP_

#include <mstd/config.hpp>

#if _MSTD_HAS_CXX20
#include <source_location>
#endif

#include <cstdio>
#include <string_view>

#include <fmt/format.h>

#include <mstd/function_view.hpp>

/**
 * @defgroup mstd_management_assert_base assert_base
 * @ingroup mstd_management
 * @brief Assertion handlers and macros with custom loggers (<mstd/assert_base.hpp>).
 * @{
 */
#pragma region DEBUGBREAK
// 1 in debug builds: _DEBUG (MSVC, /MDd or /MTd), without NDEBUG for other compilers (like assert)
#if defined(_DEBUG) || (!defined(_MSC_VER) && !defined(NDEBUG))
#define _MSTD_DEBUG_BUILD 1
#else
#define _MSTD_DEBUG_BUILD 0
#endif

#if _MSTD_DEBUG_BUILD
#ifdef _MSC_VER
#include <crtdbg.h>
#define _MSTD_DEBUGBREAK() __debugbreak()
#elif defined(__GNUC__) || defined(__clang__)
#define _MSTD_DEBUGBREAK() __builtin_trap()
#else
#include <cstdlib>
#define _MSTD_DEBUGBREAK() std::abort()
#endif
#else
#define _MSTD_DEBUGBREAK() ((void)0)
#endif
#pragma endregion

#pragma region ASSERT_DEFINES
#if _MSTD_HAS_CXX20
#define _MSTD_SOURCE_LOCATION_ARG		  const std::source_location& location
#define _MSTD_GET_SOURCE_FILE_NAME		  location.file_name()
#define _MSTD_GET_SOURCE_FUNC_NAME		  location.function_name()
#define _MSTD_GET_SOURCE_LINE			  location.line()
#define _MSTD_GET_SOURCE_COLUMN			  location.column()
#define _MSTD_PASS_SOURCE_LOCATION		  location
#define _MSTD_GET_CURRENT_SOURCE_LOCATION ::std::source_location::current()
#else
#define _MSTD_SOURCE_LOCATION_ARG  const char *file_name, size_t line, const char *func_name
#define _MSTD_GET_SOURCE_FILE_NAME file_name
#define _MSTD_GET_SOURCE_FUNC_NAME func_name
#define _MSTD_GET_SOURCE_LINE	   line
#define _MSTD_GET_SOURCE_COLUMN	   0
#define _MSTD_PASS_SOURCE_LOCATION file_name, line, func_name
// GCC/Clang (also clang-cl) first: __FUNCSIG__ is a language extension token for Clang (-Wpedantic)
#if defined(__GNUC__) || defined(__clang__)
#define _MSTD_GET_CURRENT_SOURCE_LOCATION __FILE__, __LINE__, __PRETTY_FUNCTION__
#elif defined(_MSC_VER)
#define _MSTD_GET_CURRENT_SOURCE_LOCATION __FILE__, __LINE__, __FUNCSIG__
#else
#define _MSTD_GET_CURRENT_SOURCE_LOCATION __FILE__, __LINE__, __func__
#endif
#endif
#pragma endregion // ASSERT_DEFINES

#pragma region ASSERT_BASE
// (handler, expression_string, log_error_func[, format, args...]): calls handler with an empty message if none was given
#define _MSTD_ASSERT_CALL(handler, expression, ...)                                                           \
	_MSTD_EXPAND(_MSTD_CAT(_MSTD_ASSERT_CALL_, _MSTD_IS_MANY(__VA_ARGS__))(handler, expression, __VA_ARGS__))
#define _MSTD_ASSERT_CALL_0(handler, expression, log_error_func)               \
	handler(expression, log_error_func, _MSTD_GET_CURRENT_SOURCE_LOCATION, "")
#define _MSTD_ASSERT_CALL_1(handler, expression, log_error_func, ...)                   \
	handler(expression, log_error_func, _MSTD_GET_CURRENT_SOURCE_LOCATION, __VA_ARGS__)

/**
 * @brief If expression is false: logs the message and breaks into the debugger (in debug builds).
 * @param expression checked expression
 * @param ... logger (mstd::assert_logger) and optional fmt format string with arguments
 */
#define MSTD_STOP_ASSERT_BASE(expression, ...)                                                                   \
		do {                                                                                                     \
				if (!(expression) && _MSTD_ASSERT_CALL(::mstd::stop_assert_handler, #expression, __VA_ARGS__)) { \
					_MSTD_DEBUGBREAK();                                                                          \
				}                                                                                                \
	} while (0)

/**
 * @brief If expression is false: only logs the message.
 * @param expression checked expression
 * @param ... logger (mstd::assert_logger) and optional fmt format string with arguments
 */
#define MSTD_LOG_ASSERT_BASE(expression, ...)                                                                   \
		do {                                                                                                    \
				if (!(expression)) { _MSTD_ASSERT_CALL(::mstd::log_assert_handler, #expression, __VA_ARGS__); } \
	} while (0)

/// @brief Disabled assertion, does nothing.
#define MSTD_EMPTY_ASSERT_BASE(...) ((void)0)
#pragma endregion

namespace mstd {
	/// @brief Receives formatted assertion messages.
	using assert_logger = function_view<void(std::string_view)>;

	/// @brief Formats "Assertion failed [file:function:line,column]: expression" with an optional message line.
	inline std::string format_log(const std::string_view expression, _MSTD_SOURCE_LOCATION_ARG,
	  const std::string_view message = "") {
		const std::string_view file = _MSTD_GET_SOURCE_FILE_NAME;
		const size_t slash			= file.find_last_of("/\\");
		std::string full_message =
		  fmt::format("Assertion failed [{}:{}:{},{}]: {}", slash == std::string_view::npos ? file : file.substr(slash + 1),
			_MSTD_GET_SOURCE_FUNC_NAME, _MSTD_GET_SOURCE_LINE, _MSTD_GET_SOURCE_COLUMN, expression);
			if (!message.empty()) { full_message += fmt::format("\nmessage: {}", message); }
		return full_message;
	}

	/// @brief Writes the message to stderr (logger of mstd_assert).
	inline void log_to_stderr(const std::string_view message) noexcept {
		std::fwrite(message.data(), 1, message.size(), stderr);
		std::fputc('\n', stderr);
	}

#if defined(_MSC_VER) && _MSTD_DEBUG_BUILD
	/// @brief Shows the assertion window of the C runtime library, returns true for "Retry" (break in the debugger).
	inline bool report_to_system(_MSTD_SOURCE_LOCATION_ARG, const std::string_view message) {
		return _CrtDbgReport(_CRT_ASSERT, _MSTD_GET_SOURCE_FILE_NAME, static_cast<int>(_MSTD_GET_SOURCE_LINE),
				 _MSTD_GET_SOURCE_FUNC_NAME, "%s", std::string(message).c_str()) == 1;
	}
#endif

	/// @brief Formats the assertion message and passes it to error_logger.
	template<class... Args>
	void log_assert_handler(const std::string_view expression, const assert_logger& error_logger, _MSTD_SOURCE_LOCATION_ARG,
	  fmt::format_string<Args...> fmt_format, Args&&... args) noexcept {
		error_logger(format_log(expression, _MSTD_PASS_SOURCE_LOCATION, fmt::format(fmt_format, std::forward<Args>(args)...)));
	}

	/**
	 * @brief Formats the assertion message, passes it to error_logger and reports it to the system (debug builds).
	 * @return true if the debugger should break
	 */
	template<class... Args>
	bool stop_assert_handler(const std::string_view expression, const assert_logger& error_logger, _MSTD_SOURCE_LOCATION_ARG,
	  fmt::format_string<Args...> fmt_format, Args&&... args) {
		const std::string msg =
		  format_log(expression, _MSTD_PASS_SOURCE_LOCATION, fmt::format(fmt_format, std::forward<Args>(args)...));
		error_logger(msg);
#if defined(_MSC_VER) && _MSTD_DEBUG_BUILD
		return report_to_system(_MSTD_PASS_SOURCE_LOCATION, msg);
#else
		return true;
#endif
	}
} // namespace mstd

/// @}
#endif
