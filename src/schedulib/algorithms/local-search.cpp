#include <schedulib/schedule/schedule.hpp>


namespace sl
{

	void Schedule::local_search(const size_t max_iterations)
	{
		const float target_makespan = makespan();
		const float target_tardiness = tardiness();
		for (size_t i = 0; i < max_iterations; i++) {
			
		}
	}
	
} // namespace sl
