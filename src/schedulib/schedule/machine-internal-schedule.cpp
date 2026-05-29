#include <schedulib/schedule/machine-internal-schedule.hpp>

namespace sl::_internal
{
	
	MachineInternalSchedule::MachineInternalSchedule(const float speed, const std::vector<Job>* jobs, const index_t stage_index)
		: m_speed(speed), m_jobs(jobs), m_stage_index(stage_index)
	{
		SL_ASSERT(jobs);
	}
	
    void MachineInternalSchedule::push_task(const index_t job_index, const time_t release_date)
	{
		const time_t p = m_jobs->at(job_index).task(m_stage_index).processing_time() / m_speed;
		m_current_time = std::max(m_current_time, release_date) + p;
		m_last_scheduled_job_index = job_index;
	}

    time_t MachineInternalSchedule::available_at() const
	{
		if (m_last_scheduled_job_index == _null_index) {
			return 0;
		}

		return m_current_time;
	}

} // namespace sl::_internal