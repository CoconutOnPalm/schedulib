#pragma once

#include <cstdint>
#include <thread>
#include "macro-flags.hpp"

namespace sl::options
{
	inline size_t max_threads = std::thread::hardware_concurrency();
	
} // namespace sl::options
