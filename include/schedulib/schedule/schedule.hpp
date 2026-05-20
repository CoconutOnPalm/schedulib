#pragma once

#include <unordered_map>
#include <memory>

#include "../production-line/production-line.hpp"
#include "../job/job.hpp"


namespace sl
{

	class Schedule
	{
	public:

		// struct ProcessingBlock
		// {
		// 	const time_t start_time;
		// 	const time_t processing_time;
		// 	const time_t finish_time;
		// };

		// struct MachineSchedule
		// {
		// 	const std::string job_name;
		// 	const std::string stage_name;
		// 	std::vector<ProcessingBlock> tasks;
		// };

	private:

		const std::shared_ptr<const ProductionLine> m_prod_line;
		
		// jobs map can change inside the FlexibleFlowShop class, so copy is unavoidable
		const std::unordered_map<index_t, Job> m_jobs;

		std::vector<index_t> m_schedule; // indicies of m_jobs

	public:

		Schedule(const std::shared_ptr<const ProductionLine>& prod_line, const std::unordered_map<index_t, Job>& jobs, const std::vector<index_t> job_order);
		~Schedule() = default;

		// double tardiness() const;
		// double makespan() const;

	};
	
} // namespace sl
