#pragma once

#include <format>

#include "logger.hpp"
#include "macro-flags.hpp"


// Logs info message
#define SL_INFO(msg, ...) 		::sl::_internal::GlobalLogger::info(std::format(msg, __VA_ARGS__))
// Logs warning message
#define SL_WARNING(msg, ...) 	::sl::_internal::GlobalLogger::warning(std::format(msg, __VA_ARGS__))
// Logs error message - does not abort
#define SL_ERROR(msg, ...) 	::sl::_internal::GlobalLogger::error(std::format(msg, __VA_ARGS__))
// Logs error message - aborts
#define SL_FATAL(exit_code, msg, ...) 	::sl::_internal::GlobalLogger::fatal(exit_code, std::format(msg, __VA_ARGS__))


namespace sl::_internal
{
	inline void _assert(const bool result, const std::string_view expression, const std::string_view file, const uint32_t line)
	{
		if constexpr (is_debug) {
			if (!result) {
				GlobalLogger::fatal(1, std::format(
					"ASSERTION FAILED: {}\n"
					"   | {}:{}", expression, file, line));
				std::abort();
			}
		}
	}
}


#define SL_ASSERT(expression) ::sl::_internal::_assert(expression, #expression, __FILE__, __LINE__)