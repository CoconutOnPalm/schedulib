#include <schedulib/schedule/schedule.hpp>

#include <schedulib/util/macros.hpp>


namespace sl
{
	
	Schedule::Schedule(const std::shared_ptr<const ProductionLine>& prod_line, const std::unordered_map<index_t, Job>& jobs, const std::vector<index_t> job_order)
		: m_prod_line(prod_line)
		, m_jobs(jobs) // copy
		, m_schedule(job_order)
	{
		if (m_jobs.size() != m_schedule.size()) {
			SL_FATAL(1, "Internal error: Job schedule does not match the job data: jobs.size()={}, schedule.size()={}", m_jobs.size(), m_schedule.size());
		}
		std::println("schedule created");
	}
	
} // namespace sl
