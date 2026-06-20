#pragma once

#include <string>
#include <vector>
#include <span>

#include "../production-line/production-line.hpp"
#include "task.hpp"


namespace sl
{
	
	class Job
	{
	public:

		const std::string name;
		const time_t release_date;
		const time_t due_date;
		const float weight;

	private:

		const uint64_t m_uuid;
		const size_t m_stage_count;
		std::vector<Task> m_tasks;

	public:

		Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const float weight = 1.f);
		Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const float weight = 1.f);
		Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task>& tasks, const float weight = 1.f);

		bool add_task(const size_t stage_index, const time_t processing_time, const time_t setup_time);

		const Task& task(const size_t stage_index) const;
		const Task& operator[](const size_t stage_index) const { return task(stage_index); }

		const std::vector<Task>& tasks() const { return m_tasks; }
		inline size_t available_stages() const { return m_stage_count; }

		inline uint64_t uuid() const { return m_uuid; }


		static time_t setup_time(const Job& prev_job, const Job& this_job, const size_t stage_index);
		static time_t setup_time(const Job& this_job, const size_t stage_index);

	private:

		void preload_tasks();

	};
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::Job, char_T> : std::formatter<std::string>
{
	auto format(const sl::Job& job, std::format_context& ctx) const
	{
		return std::formatter<std::string>::format(std::format("Job{{name='{}', r={}, d={}, w={}}}", job.name, job.release_date, job.due_date, job.weight), ctx);
	}
};
