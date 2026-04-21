#pragma once

#include "../../global.hpp"


namespace ffs
{
	
	struct Task
	{
		Task(const size_t stage_index, const time_t processing_time, const time_t setup_time)
			: stage_index(stage_index), processing_time(processing_time), setup_time(setup_time)
		{}

		const size_t stage_index;
		const time_t processing_time;
		const time_t setup_time;
	};
	
} // namespace ffs
