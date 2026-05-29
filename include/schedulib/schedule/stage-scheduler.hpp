#pragma once

#include <vector>
#include <unordered_map>

#include "machine-internal-schedule.hpp"
#include "../production-line/stage.hpp"
#include "../job/job.hpp"


namespace sl::_internal
{
	
	// assigns jobs vector to machines on stage s
	class StageScheduler
	{
	private:

		std::vector<MachineInternalSchedule> m_machine_schedule;

	public:

		StageScheduler(const Stage& stage, const index_t stage_index, const std::vector<Job>* const jobs);
	
		struct ScheduleResult { index_t machine{}; index_t predecessor{}; };
		ScheduleResult schedule_job(const index_t job_index, const time_t release_date);
		// index_t scheduled_at(const index_t job_index);

		index_t next_available() const;
	};
	
} // namespace sl
