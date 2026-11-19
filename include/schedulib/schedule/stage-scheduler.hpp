#pragma once

#include "machine-assigner.hpp"
#include "../production-line/stage.hpp"
#include "../job/job.hpp"


namespace sl::_internal
{
	
	// assigns jobs vector to machines on stage s
	class StageScheduler
	{
	private:

		// lives only inside an object owning std::vector<Job>
		const std::vector<const Job*> m_jobs;
		std::vector<MachineInternalSchedule> m_machine_schedule;
		index_t m_last_scheduled_job_index { _internal::null_index };
		time_t m_current_time {0};

		MachineAssigner m_machine_assigner;

	public:

		StageScheduler(const Stage& stage, const index_t stage_index, const std::vector<const Job*>& jobs);
		StageScheduler(const Stage& stage, const index_t stage_index, const std::vector<Job>& jobs);
	
		struct ScheduleResult { index_t machine{}; index_t predecessor{}; };
		auto schedule_job(const index_t job_index, const time_t release_date) -> std::expected<ScheduleResult, ::sl::Error>;

		index_t best_available(const index_t job_index) const;
		index_t next_available() const;
		inline time_t current_time() const { return m_current_time; }
		index_t last_scheduled() const;

	private:

		void update_current_time();
	};
	
} // namespace sl
