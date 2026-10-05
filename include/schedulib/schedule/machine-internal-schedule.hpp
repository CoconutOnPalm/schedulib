#pragma once

#include <vector>

#include "../job/job.hpp"
#include "../util/macros.hpp"


namespace sl::_internal
{

	class MachineInternalSchedule
	{
	private:

		const double m_speed {1.0}; // machine speed
		index_t m_last_scheduled_job_index {null_index};
		time_t m_current_time {0};

		const std::vector<const Job*>& m_jobs; // lives only inside StageScheduler
		const index_t m_stage_index {};

	public:

		MachineInternalSchedule(const double speed, const std::vector<const Job*>& jobs, const index_t stage_index);
		~MachineInternalSchedule() = default;
		
		void push_task(const index_t job_index, const time_t release_date);

		time_t current_time() const;
		index_t last_scheduled() const { return m_last_scheduled_job_index; }
		inline time_t speed() const { return m_speed; }
	};

} // namespace sl::_internal
