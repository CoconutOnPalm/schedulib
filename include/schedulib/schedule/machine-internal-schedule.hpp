#pragma once

#include <vector>

#include "../job/job.hpp"
#include "../util/macros.hpp"


namespace sl::_internal
{

	class MachineInternalSchedule
	{
	private:

		const float m_speed {1.f}; // machine speed
		index_t m_last_scheduled_job_index {_null_index};
		time_t m_current_time {0};

		const std::vector<Job>* const m_jobs;
		const index_t m_stage_index {};

	public:

		MachineInternalSchedule(const float speed, const std::vector<Job>* jobs, const index_t stage_index);
		~MachineInternalSchedule() = default;
		
		void push_task(const index_t job_index, const time_t release_date);

		time_t available_at() const;
		index_t last_scheduled() const { return m_last_scheduled_job_index; }
	};

} // namespace sl::_internal
