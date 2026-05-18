#pragma once

#include <string>
#include <vector>
#include <span>

#include "../production-line/production-line.hpp"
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
		const size_t m_stage_count;

	public:

		Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const float weight = 1.f);
		Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const float weight = 1.f);
		Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task>& tasks, const float weight = 1.f);

		bool add_task(const size_t stage_index, const time_t processing_time);

		const std::vector<Task>& tasks() const { return m_tasks; }


	private:

		void preload_tasks();

	};
	
} // namespace ffs
