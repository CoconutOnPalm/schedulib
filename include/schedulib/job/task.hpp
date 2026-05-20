#pragma once

#include "../global.hpp"


namespace sl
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
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::Task, char_T> : std::formatter<std::string>
{
	auto format(const sl::Task& task, std::format_context& ctx) const
	{
		return std::formatter<std::string>::format(std::format("Task{{stage={}, p={}}}", task.stage_index, task.processing_time), ctx);
	}
};