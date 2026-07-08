#pragma once

#include <format>

#include "logger.hpp"
#include "macro-flags.hpp"
#include "misc.hpp"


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


namespace sl::_internal
{
	inline void _assert(const bool result, const std::string_view expression, const std::string_view file, const uint32_t line)
	{
		if constexpr (is_debug) {
			if (!result) {
				std::println(std::cerr, "\033[2m| {}:{}\033[0m", file, line);
				GlobalLogger::fatal(1, "ASSERTION FAILED: {}", expression);
				std::abort();
			}
		}
	}
}


#define SL_ASSERT(expression) ::sl::_internal::_assert(static_cast<bool>(expression), #expression, __FILE__, __LINE__)

#define SL_SOFT_ASSERT(expression, error_code, msg, ...) if (!(expression)) { SL_INTERNAL_ERROR(msg, ## __VA_ARGS__); return std::unexpected(::sl::Error(error_code, std::format(msg, ## __VA_ARGS__))); }

#define SL_QUIET_ASSERT(expression, error_code, msg, ...) if (!(expression)) { return std::unexpected(::sl::Error(error_code, std::format(msg, ## __VA_ARGS__))); }

#define SL_RECOVERABLE_ASSERT(expression, ret_val, msg, ...) if (!(expression)) { SL_INTERNAL_ERROR(msg, ## __VA_ARGS__); return ret_val; }

#define SL_FLOAT_EQ(a, b) ::sl::_internal::float_equal<float>(a, b, std::numeric_limits<float>::epsilon())

#define SL_RESTORER(var) const ::sl::_internal::Restorer<typename std::decay<decltype(var)>::type> __sl_restorer_##var(var)