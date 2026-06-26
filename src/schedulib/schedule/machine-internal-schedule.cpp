#include <schedulib/schedule/machine-internal-schedule.hpp>

namespace sl::_internal
{
	
	MachineInternalSchedule::MachineInternalSchedule(const float speed, const std::vector<Job>& jobs, const index_t stage_index)
		: m_speed(speed), m_jobs(jobs), m_stage_index(stage_index)
	{}
	
    void MachineInternalSchedule::push_task(const index_t job_index, const time_t release_date)
	{
		SL_ASSERT(job_index < m_jobs.size()); 
		const time_t p = m_jobs[job_index].task(m_stage_index).processing_time() / m_speed;
		
		time_t s = 
			(m_last_scheduled_job_index != _internal::null_index)
			? Job::setup_time(m_jobs[m_last_scheduled_job_index], m_jobs[job_index], m_stage_index)
			: Job::setup_time(m_jobs[job_index], m_stage_index);
			// : m_jobs->at(job_index).task(m_stage_index).setup_time();

		// we can setup the next job while waiting for the next one
		const time_t gap = 
			(m_last_scheduled_job_index != _internal::null_index)
			? std::max(m_current_time, release_date) - m_current_time
			: 0; // TODO: start setup at t=0

		s = std::max(s - gap, static_cast<time_t>(0));

		m_current_time = std::max(m_current_time, release_date) + s + p;
		m_last_scheduled_job_index = job_index;
	}

    time_t MachineInternalSchedule::current_time() const
	{
		if (m_last_scheduled_job_index == null_index) {
			return 0;
		}

		return m_current_time;
	}

} // namespace sl::_internal