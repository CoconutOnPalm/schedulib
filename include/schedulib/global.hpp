#pragma once

#include <cstddef>
#include <cstdint>


namespace sl
{
	
	using index_t = std::size_t;
	using time_t = float;

	namespace _internal 
	{
		constexpr size_t max_elem_display_count = 3;
		constexpr index_t _null_index = static_cast<index_t>(-1);
	}
	
} // namespace sl