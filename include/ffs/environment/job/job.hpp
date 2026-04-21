#pragma once

#include <string>
#include <vector>
#include <span>

#include "task.hpp"


namespace ffs
{
	
	class Job
	{
	public:

		const std::string name;
		const time_t release_date;
		const time_t due_date;
		const float weight;

	private:

		std::vector<Task> m_tasks;

	public:

		Job(const std::string_view name, const time_t release_date, const time_t due_date, const float weight = 1.f);
		Job(const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const float weight = 1.f);
		Job(const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task>& tasks, const float weight = 1.f);

		size_t add_task(const time_t processing_time, const time_t setup_time);

		const std::vector<Task>& tasks() const { return m_tasks; }

	};
	
} // namespace ffs
