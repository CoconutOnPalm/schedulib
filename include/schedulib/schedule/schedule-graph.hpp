#pragma once

#include <vector>
#include <unordered_map>
#include <ostream>


#include "../global.hpp"
#include "../job/job.hpp"


namespace sl
{

	class ScheduleGraph
	{
	public:

		struct SGNode
		{
			index_t job_index {};
			time_t p {}; // processing time (accounted for machine speed)
			index_t predecessor {_internal::_null_index};
			time_t makespan { 0 }; // total time on this node
			time_t start { 0 };
			time_t finish { 0 };
			index_t machine_index { _internal::_null_index };
		};

	private:

		std::vector<std::unordered_map<index_t, SGNode>> m_graph;
		const size_t m_job_count;

	public:

		ScheduleGraph(const size_t stage_count, const size_t job_count);
		~ScheduleGraph() = default;

		bool add_task(const index_t stage_index, const index_t job_index, const index_t machine_index, const time_t p, const time_t release, const index_t predecessor_job_index);

		time_t makespan_at(const index_t stage_index, const index_t job_index) const;

		void dump(std::ostream& out) const;

	};

} // namespace sl
