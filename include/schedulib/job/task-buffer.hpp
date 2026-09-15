#pragma once

#include <vector>

#include "task.hpp"

namespace sl
{

	class TaskBuffer
	{
	private:

		const size_t m_stage_count;
		size_t m_counter {0};
		std::vector<sl::Task> m_tasks;

	public:

		TaskBuffer(const size_t stage_count);

		void add(const time_t processing_time, const time_t setup_time, const std::string_view family = {});
		void add_empty();

		inline std::vector<sl::Task> tasks() { 
			if (m_tasks.size() != m_stage_count) {
				SL_WARNING("Not enough tasks added: required {}, got {}", m_stage_count, m_tasks.size());
			}
			return std::move(m_tasks); 
		}
	};
	
} // namespace sl
