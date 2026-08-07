#include <schedulib/schedule/schedule.hpp>


namespace sl
{

	void Schedule::local_search(const size_t max_iterations)
	{
		using namespace sl::_internal;
		const float target_makespan = makespan();
		const float target_tardiness = tardiness();

		const std::vector<index_t> order {0, 1, 5, 3, 4, 2};
		const ScheduleGraph new_graph = reconstruct_graph(m_schedule_graph, 1, order);
		dump_to_file_impl(new_graph, "dev/exp_localsearch.yaml");
		for (size_t i = 0; i < max_iterations; i++) {

		}
	}
	
} // namespace sl
