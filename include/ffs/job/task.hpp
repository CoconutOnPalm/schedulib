#pragma once

#include "../global.hpp"


namespace ffs
{
	
	struct Task
	{
		Task(const size_t stage_index, const time_t processing_time)
			: stage_index(stage_index), processing_time(processing_time)
		{}

		~Task() = default;

		const size_t stage_index {};
		time_t processing_time {};
	};
	
} // namespace ffs
