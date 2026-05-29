#include <schedulib/schedule/schedule.hpp>

#include <schedulib/util/macros.hpp>
#include <schedulib/schedule/stage-scheduler.hpp>


namespace sl
{
	
	Schedule::Schedule(const std::shared_ptr<const ProductionLine>& prod_line, const std::vector<Job>& jobs, const std::vector<index_t> job_order)
		: m_prod_line(prod_line)
		, m_jobs(jobs) // copy
		, m_schedule(job_order)
	{
		if (m_jobs.size() != m_schedule.size()) {
			SL_FATAL(1, "Internal error: Job schedule does not match the job data: jobs.size()={}, schedule.size()={}", m_jobs.size(), m_schedule.size());
		}
	}


	time_t Schedule::makespan() const 
	{
		SL_ASSERT(m_jobs.size() == m_schedule.size());

		if (m_schedule.empty() || m_prod_line->stage_count() == 0) {
			return 0;
		}

		// obtain makespan from critical path
		struct CmaxGraphNode {
			struct Predecessor {
				size_t i{}, j{};
			};
			index_t job_index {};
			time_t p {}; // processing time (accounted for machine speed)
			index_t predecessor {_internal::_null_index};
			time_t makespan {0}; // total time on this node
		};

		using namespace _internal;

		std::vector<std::vector<CmaxGraphNode>> makespan_graph; makespan_graph.reserve(m_prod_line->stage_count());
		for (size_t s /*stage*/ = 0; s < m_prod_line->stage_count(); s++) {
			std::vector<CmaxGraphNode> row; 
			row.reserve(m_schedule.size());

			StageScheduler stage_scheduler(m_prod_line->at(s), s, &m_jobs);
			// for (size_t i = 0; i < m_schedule.size(); i++) {
			for (const size_t i : m_schedule) {
				const index_t job_index = i;
				const auto [m, pred] = stage_scheduler.schedule_job(job_index, m_jobs[job_index].release_date);
				row.emplace_back(CmaxGraphNode{
					.job_index = job_index,
					.p = m_jobs[job_index].task(s).processing_time() / m_prod_line->at(s).machine(m).speed,
					.predecessor = pred,
				});
			}
			makespan_graph.emplace_back(std::move(row));
		}

		for (size_t i = 0; i < makespan_graph.size(); i++) {
			for (const size_t j : m_schedule) {
			// for (size_t j = 0; j < makespan_graph[i].size(); j++) {
				const time_t up_p = 	(i > 0) ? makespan_graph[i - 1][j].makespan : 0;
				const time_t left_p = 	(j > 0 && makespan_graph[i][j].predecessor != _null_index) ? makespan_graph[i][makespan_graph[i][j].predecessor].makespan : 0; // # machines >= 1
				const time_t pred_p = std::max(up_p, left_p);
				makespan_graph[i][j].makespan = pred_p + makespan_graph[i][j].p;
			}
		}

		for (size_t i = 0; i < makespan_graph.size(); i++) {
			for (size_t j = 0; j < makespan_graph[i].size(); j++) {
				std::print("{:<2} ", makespan_graph[i][j].makespan);
			}
			std::println();
		}

		return makespan_graph.back().back().makespan;
	}
	
} // namespace sl
