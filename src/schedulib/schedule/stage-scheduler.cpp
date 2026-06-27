#include <schedulib/schedule/stage-scheduler.hpp>

#include <algorithm>


namespace sl::_internal
{
	
	StageScheduler::StageScheduler(const Stage& stage, const index_t stage_index, const std::vector<Job>& jobs)
		: m_machine_assigner(stage_index, stage.machines(), jobs)
		, m_jobs(jobs)
	{
		m_machine_schedule.reserve(stage.machine_count());
		for (const Machine& m : stage.machines()) {
			m_machine_schedule.emplace_back(m.speed(), jobs, stage_index);
		}
	}
	
	StageScheduler::ScheduleResult StageScheduler::schedule_job(const index_t job_index, const time_t release_date)
	{
		SL_ASSERT(job_index < m_jobs.size());
		// use machine assigner instead of next_available()
		// const index_t machine = next_available();
		// const time_t t = std::max(m_current_time, release_date);
		const index_t machine = m_machine_assigner.assign(m_current_time, job_index, m_machine_schedule);
		if (machine >= m_machine_schedule.size()) {
			std::string reason = machine == _internal::null_index ? "machine is null" : "machine index out of range";
			SL_INTERNAL_ERROR("Could not schedule job [{}]: {}", job_index, reason);
			return StageScheduler::ScheduleResult {
				.machine = _internal::null_index,
				.predecessor = _internal::null_index,
			};
		}
		const index_t predecessor = m_machine_schedule[machine].last_scheduled();
		m_machine_schedule[machine].push_task(job_index, release_date);
		m_last_scheduled_job_index = job_index;
		update_current_time();
		return StageScheduler::ScheduleResult{
			.machine = machine,
			.predecessor = predecessor
		};
	}

	index_t StageScheduler::next_available() const
	{
		auto min_itr = std::ranges::min_element(m_machine_schedule, [](const MachineInternalSchedule& left, const MachineInternalSchedule& right) -> bool {
			return 
				left.current_time() == right.current_time()
				? left.speed() < right.speed()
				: left.current_time() < right.current_time();
		});

		return std::ranges::distance(m_machine_schedule.begin(), min_itr);
	}

	index_t StageScheduler::last_scheduled() const 
	{
		return m_last_scheduled_job_index;
		// const index_t machine = next_available();
		// return m_machine_schedule[machine].last_scheduled();
	}

	void StageScheduler::update_current_time()
	{
		m_current_time = m_machine_schedule[next_available()].current_time();
	}

} // namespace sl::_internal
