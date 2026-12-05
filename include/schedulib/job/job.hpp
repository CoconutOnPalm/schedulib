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
	private:

		const std::string m_name;
		time_t m_release_date;
		time_t m_due_date;
		double m_weight;

		const size_t m_stage_count;
		std::vector<Task> m_tasks;

		size_t m_current_stage_index {0};

		double m_total_p;

	public:

		Job(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, const double weight = 1.0);
		Job(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const double weight = 1.0);
		Job(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task> tasks, const double weight = 1.0);

		Job& add_task(const index_t stage_index, const time_t processing_time, const time_t setup_time, const std::string_view family = "");
		Job& add_task(const time_t processing_time, const time_t setup_time, const std::string_view family = "");

		std::string name() const { return m_name; }
		void release_date(const double release_date) { m_release_date = release_date; }
		time_t release_date() const { return m_release_date; }
		void due_date(const double due_date) { m_due_date = due_date; }
		time_t due_date() const { return m_due_date; }
		void weight(const double weight) { m_weight = weight; }
		double weight() const { return m_weight; }

		const Task& task_at(const index_t stage_index) const;
		const Task& operator[](const index_t stage_index) const { return task_at(stage_index); }

		const std::vector<Task>& tasks() const { return m_tasks; }
		size_t available_stages() const { return m_stage_count; }

		// \sum{p_ij} of this job, not accounting for setup times and machine speeds
		double total_processing_time() const { return m_total_p; }

		static time_t setup_time(const Job& prev_job, const Job& this_job, const index_t stage_index);
		static time_t setup_time(const Job& this_job, const index_t stage_index);

		friend bool operator==(const Job& left, const Job& right) {
			return (
				left.name() == right.name() && 
				left.release_date() == right.release_date() &&
				left.due_date() == right.due_date() &&
				left.weight() == right.weight() &&
				left.tasks() == right.tasks()
			);
		}

	private:

		void preload_tasks();
		void calculate_total_p();

	};

} // namespace sl


template <typename char_T>
struct std::formatter<sl::Job, char_T> : std::formatter<std::string>
{
	auto format(const sl::Job& job, std::format_context& ctx) const
	{
		return std::formatter<std::string>::format(std::format("Job{{name='{}', r={}, d={}, w={}}}", job.name(), job.release_date(), job.due_date(), job.weight()), ctx);
	}
};
