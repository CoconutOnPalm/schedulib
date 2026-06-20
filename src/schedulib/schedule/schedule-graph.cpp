#include <schedulib/schedule/schedule-graph.hpp>

#include <schedulib/util/macros.hpp>


namespace sl
{
	
	ScheduleGraph::ScheduleGraph(const size_t stage_count, const std::vector<Job>& jobs)
		: m_graph(stage_count, std::unordered_map<index_t, SGNode>{}), m_jobs(jobs)
	{}
	
	bool ScheduleGraph::add_task(const index_t stage_index, const index_t job_index, const index_t predecessor_job_index, const index_t machine_index, const time_t p)
	{
		if (m_graph.empty()) {
			return false;
		}

		if (job_index == _internal::null_index) {
			SL_ERROR("job index is null");
			return false;
		}
		
		SL_ASSERT(stage_index < m_graph.size());

		auto& stage = m_graph[stage_index];
		const Job& job = m_jobs[job_index];

		if (predecessor_job_index != _internal::null_index && !stage.contains(predecessor_job_index)) {
			SL_ERROR("job index [{}] not present in Schedule Graph at stage [{}] (predecessor of [{}])", predecessor_job_index, stage_index, job_index);
			return false;
		}
		if (stage_index > 0 && !m_graph[stage_index - 1].contains(job_index)) {
			SL_ERROR("job index '{}' parent not present in Schedule Graph at stage '{}'", job_index, stage_index - 1);
			return false;
		}

		// release date
		const time_t r_up = (stage_index > 0) ? m_graph[stage_index - 1][job_index].data.finish : 0;
		const time_t r_pred = (predecessor_job_index != _internal::null_index) ? stage[predecessor_job_index].data.finish : 0;
		const time_t r = std::max(std::max(r_up, r_pred), job.release_date);

		// setup time
		time_t s = 
			(predecessor_job_index != _internal::null_index)
			? Job::setup_time(m_jobs[predecessor_job_index], job, stage_index)
			: Job::setup_time(job, stage_index);
			// : job.task(stage_index).setup_time();

		const time_t gap = 
			(predecessor_job_index != _internal::null_index)
			? stage[predecessor_job_index].data.finish - s
			: 0;

		s -= gap; // we setup the next job while waiting it

		// makespan
		const time_t cmax_up = (stage_index > 0) ? m_graph[stage_index - 1][job_index].makespan : 0;
		const time_t cmax_pred = (predecessor_job_index != _internal::null_index) ? stage[predecessor_job_index].makespan : 0;
		const time_t makespan = std::max(std::max(cmax_up, cmax_pred), job.release_date) + s + p;

		const bool created = stage.emplace(job_index, SGNode {
			.job_index = job_index,
			.predecessor = predecessor_job_index,
			.makespan = makespan,
			.machine_index = machine_index,
			.data = JobData {
				.p = p,
				.setup = s,
				.start = r,
				.finish = r + s + p,
			},
		}).second;

		return created;
	}


	time_t ScheduleGraph::makespan_at(const index_t stage_index, const index_t job_index) const
	{
		SL_ASSERT(stage_index < m_graph.size());
		const auto node_itr = m_graph[stage_index].find(job_index);
		if (node_itr == m_graph[stage_index].end()) {
			SL_ERROR("job '{}' not found at stage '{}'", job_index, stage_index);
			return 0;
		}

		const SGNode& node = node_itr->second;
		return node.data.finish;
	}


	void ScheduleGraph::dump(std::ostream& out) const 
	{
		for (const auto& stage : m_graph) {
			for (const auto& [j, node] : stage) {
				out << std::format("#{},{}>{}:{}@{}|", node.job_index, node.machine_index, node.data.start, node.data.finish, node.data.setup + node.data.p);
			}
			out << std::endl;
		}
	}
	

} // namespace sl
