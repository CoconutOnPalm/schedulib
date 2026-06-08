#pragma once

#include <unordered_map>
#include <memory>

#include "../production-line/production-line.hpp"
#include "../job/job.hpp"
#include "schedule-graph.hpp"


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
		const std::vector<Job> m_jobs;

		std::vector<index_t> m_schedule; // indicies of m_jobs
		ScheduleGraph m_schedule_graph;

	public:

		Schedule(const std::shared_ptr<const ProductionLine>& prod_line, const std::vector<Job>& jobs, const std::vector<index_t> job_order);
		~Schedule() = default;

		// time_t tardiness() const;
		time_t makespan() const;

		void dump_to_file(const std::string_view path);

	private:

		void construct_graph();

	};
	
} // namespace sl
