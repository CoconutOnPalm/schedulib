#include <schedulib/schedule/schedule-graph.hpp>

#include <schedulib/util/macros.hpp>


namespace sl
{
	
	ScheduleGraph::ScheduleGraph(const size_t stage_count, const size_t job_count)
		: m_graph(stage_count, std::unordered_map<index_t, SGNode>{}), m_job_count(job_count)
	{}
	
	bool ScheduleGraph::add_task(const index_t stage_index, const index_t job_index, const index_t machine_index, const time_t p, const time_t release, const index_t predecessor_job_index)
	{
		if (m_graph.empty()) {
			return false;
		}
		
		SL_ASSERT(stage_index < m_graph.size());

		auto& stage = m_graph[stage_index];

		if (predecessor_job_index != _internal::_null_index && !stage.contains(predecessor_job_index)) {
			SL_ERROR("job index [{}] not present in Schedule Graph at stage [{}] (predecessor of [{}])", predecessor_job_index, stage_index, job_index);
			return false;
		}
		if (stage_index > 0 && !m_graph[stage_index - 1].contains(job_index)) {
			SL_ERROR("job index '{}' parent not present in Schedule Graph at stage '{}'", job_index, stage_index - 1);
			return false;
		}

		const time_t r_up = (stage_index > 0) ? m_graph[stage_index - 1][job_index].finish : 0;
		const time_t r_pred = (predecessor_job_index != _internal::_null_index) ? stage[predecessor_job_index].finish : 0;
		const time_t r = std::max(std::max(r_up, r_pred), release);

		const time_t cmax_up = (stage_index > 0) ? m_graph[stage_index - 1][job_index].makespan : 0;
		const time_t cmax_pred = (predecessor_job_index != _internal::_null_index) ? stage[predecessor_job_index].makespan : 0;
		const time_t makespan = std::max(cmax_up, cmax_pred) + p;

		const bool created = stage.emplace(job_index, SGNode {
			.job_index = job_index,
			.p = p,
			.predecessor = predecessor_job_index,
			.makespan = makespan,
			.start = r,
			.finish = r + p,
			.machine_index = machine_index,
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
		return node.makespan;
	}


	void ScheduleGraph::dump(std::ostream& out) const 
	{
		for (const auto& stage : m_graph) {
			for (const auto& [j, node] : stage) {
				out << std::format("#{},{}>{}:{}@{}|", node.job_index, node.machine_index, node.start, node.finish, node.p);
			}
			out << std::endl;
		}
	}
	

} // namespace sl
