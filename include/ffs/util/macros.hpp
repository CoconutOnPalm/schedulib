#pragma once

#include <format>

#include "logger.hpp"


// Logs info message
#define FFS_INFO(msg, ...) 		::ffs::_internal::GlobalLogger::info(std::format(msg, __VA_ARGS__))
// Logs warning message
#define FFS_WARNING(msg, ...) 	::ffs::_internal::GlobalLogger::warning(std::format(msg, __VA_ARGS__))
// Logs error message - does not abort
#define FFS_ERROR(msg, ...) 	::ffs::_internal::GlobalLogger::error(std::format(msg, __VA_ARGS__))
// Logs error message - aborts
#define FFS_FATAL(msg, ...) 	::ffs::_internal::GlobalLogger::fatal(std::format(msg, __VA_ARGS__))


namespace ffs::_internal
{
	inline void _assert(bool result, std::string_view expression, std::string_view file, uint32_t line)
	{
		#ifndef NDEBUG
		if (!result) [[unlikely]] {
			GlobalLogger::fatal(std::format("ASSERTION FAILED: {}\n            | {}:{}", expression, file, line));
			std::abort();
		}
		#endif
	}
}


#define FFS_ASSERT(expression) ::ffs::_internal::_assert(expression, #expression, __FILE__, __LINE__)