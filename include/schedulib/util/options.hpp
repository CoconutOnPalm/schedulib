#pragma once

#include <cstdint>
#include "macro-flags.hpp"

namespace sl::options
{
	inline size_t multithread = _internal::is_release;
	
} // namespace sl::options
