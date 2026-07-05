#pragma once

#include "job.hpp"


namespace sl
{
	
	class JobBuffer
	{
	private:

		std::vector<Job> m_jobs;
		const size_t m_stage_count;

	public:
	
		// production line ref is to force user to reference an existing production line
		// instead of just passing an arbitrary value
		
		JobBuffer(const sl::ProductionLine& production_line, const size_t predicted_job_count = 0);
		JobBuffer(const JobBuffer&) = default;
		JobBuffer(JobBuffer&&) = default;
		~JobBuffer() = default;

		Job& push(const std::string_view name, const time_t release_date, const time_t due_date, const time_t weight = 1.f) {
			return m_jobs.emplace_back(m_stage_count, name, release_date, due_date, weight);
		}

		Job& push(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const float weight = 1.f) {
			return m_jobs.emplace_back(m_stage_count, name, release_date, due_date, std::forward<std::vector<Task>>(tasks), weight);
		}
		
		Job& push(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task> tasks, const float weight = 1.f) {
			return m_jobs.emplace_back(m_stage_count, name, release_date, due_date, tasks, weight);
		}

		const std::vector<Job>& jobs() const {
			return m_jobs;
		}

		std::vector<Job>&& move_jobs() {
			return std::move(m_jobs);
		}

	};
	
} // namespace sl
