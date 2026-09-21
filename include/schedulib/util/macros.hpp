#pragma once

#include <format>
#include <source_location>

#include "logger.hpp"
#include "macro-flags.hpp"
#include "misc.hpp"


// Logs debug message
#define SL_DEBUG(msg, ...) 		::sl::_internal::GlobalLogger::debug(msg, ## __VA_ARGS__)
// Logs info message
#define SL_INFO(msg, ...) 		::sl::_internal::GlobalLogger::info(msg, ## __VA_ARGS__)
// Logs warning message
#define SL_WARNING(msg, ...) 	::sl::_internal::GlobalLogger::warning(msg, ## __VA_ARGS__)
// Logs error message - does not abort
#define SL_ERROR(msg, ...) 	::sl::_internal::GlobalLogger::error(msg, ## __VA_ARGS__)
// Logs error message - aborts
#define SL_FATAL(exit_code, msg, ...) 	::sl::_internal::GlobalLogger::fatal(exit_code, msg, ## __VA_ARGS__)
// Logs internal error message - aborts
#define SL_INTERNAL_ERROR(msg, ...) ::sl::_internal::GlobalLogger::internal_error(__FILE__, __LINE__, msg, ## __VA_ARGS__)

// TODO: remove after full g++-16 support for the latest Ubuntu LTS
#ifdef __cpp_lib_debugging
#include <debugging>
namespace sl::_internal
{
	inline void _assert(const bool result, const std::string_view expression, const std::source_location location = std::source_location::current())
	{
		if constexpr (is_debug) {
			if (!result) {
				std::println(std::cerr, "\033[2m| {}:{}:{}", location.file_name(), location.line(), location.column());
				std::println(std::cerr, "| in '{}':\033[0m", location.function_name());
				GlobalLogger::fatal(1, "ASSERTION FAILED: {}", expression);
				std::breakpoint();
			}
		}
	}
}

#define SL_UNREACHABLE do { SL_INTERNAL_ERROR("should not have reached"); std::breakpoint(); } while (false)

#else
#include <csignal>
namespace sl::_internal
{
	inline void _assert(const bool result, const std::string_view expression, const std::source_location location = std::source_location::current())
	{
		if constexpr (is_debug) {
			if (!result) {
				std::println(std::cerr, "\033[2m| {}:{}:{}", location.file_name(), location.line(), location.column());
				std::println(std::cerr, "| in '{}':\033[0m", location.function_name());
				GlobalLogger::fatal(1, "ASSERTION FAILED: {}", expression);
				std::raise(SIGTRAP);
			}
		}
	}
}

#define SL_UNREACHABLE do { SL_INTERNAL_ERROR("should not have reached"); std::raise(SIGTRAP); } while (false)

#endif


#define SL_ASSERT(expression) ::sl::_internal::_assert(static_cast<bool>(expression), #expression)

#define SL_SOFT_ASSERT(expression, error_code, msg, ...) if (!(expression)) { SL_INTERNAL_ERROR(msg, ## __VA_ARGS__); return std::unexpected(::sl::Error(error_code, std::format(msg, ## __VA_ARGS__))); }

#define SL_SOFT_ERROR(expression, error_code, msg, ...) if (!(expression)) { SL_ERROR(msg, ## __VA_ARGS__); return std::unexpected(::sl::Error(error_code, std::format(msg, ## __VA_ARGS__))); }

#define SL_QUIET_ASSERT(expression, error_code, msg, ...) if (!(expression)) { return std::unexpected(::sl::Error(error_code, std::format(msg, ## __VA_ARGS__))); }

#define SL_RECOVERABLE_ASSERT(expression, ret_val, msg, ...) if (!(expression)) { SL_INTERNAL_ERROR(msg, ## __VA_ARGS__); return ret_val; }

#define SL_RETURN_ON_ERROR(expression, error_code, msg, ...) if (!(expression)) { SL_ERROR(msg, ## __VA_ARGS__); return std::unexpected(::sl::Error(error_code, std::format(msg, ## __VA_ARGS__))); }

#define SL_FLOAT_EQ(a, b) ::sl::_internal::float_equal<float>(a, b, std::numeric_limits<float>::epsilon())

#define SL_RESTORER(var) const ::sl::_internal::Restorer<typename std::decay<decltype(var)>::type> __sl_restorer_##var(var)
