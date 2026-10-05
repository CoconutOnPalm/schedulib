#pragma once

#include <cstddef>
#include <cstdint>


namespace sl
{
	
	using index_t = std::size_t;
	using time_t = double;

	static_assert(std::is_floating_point_v<time_t>, "time_t must be of floating point type");
	static_assert(std::is_integral_v<index_t>, "index_t must be of integral type");

	namespace _internal 
	{
		constexpr size_t max_elem_display_count = 3;
		constexpr index_t null_index = static_cast<index_t>(-1);
	}
	
} // namespace sl