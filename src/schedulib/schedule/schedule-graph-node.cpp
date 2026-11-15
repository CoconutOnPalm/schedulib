#include <schedulib/schedule/schedule-graph-node.hpp>


namespace sl::_internal
{

	SGNode::SGNode(const index_t job_index, const index_t stage_index, const index_t machine_index, JobData&& job_data, Position&& predecessor, const index_t in_order_index, const size_t stage_count)
		: m_job_index(job_index)
		, m_stage_index(stage_index)
		, m_stage_count(stage_count)
		, m_machine_index(machine_index)
		, m_position(stage_index, job_index)
		, m_left_parent(predecessor)
		, m_in_order_index(in_order_index)
		, m_job_data(job_data)
	{}
	
} // namespace sl::_internal
