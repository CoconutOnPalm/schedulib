#include <schedulib/schedule/schedule.hpp>

#include <ranges>

namespace sl
{
	static std::vector<index_t> swap_jobs(const std::span<const index_t> order, const index_t a, const index_t b)
	{
		index_t idx_a = _internal::null_index;
		index_t idx_b = _internal::null_index;
		for (size_t i = 0; i < order.size(); i++) {
			if (order[i] == a) {
				idx_a = i;
				if (idx_a != _internal::null_index && idx_b != _internal::null_index) {
					break;
				}
			}
			else if (order[i] == b) {
				idx_b = i;
				if (idx_a != _internal::null_index && idx_b != _internal::null_index) {
					break;
				}
			}
		}

		SL_ASSERT(idx_a != _internal::null_index);
		SL_ASSERT(idx_b != _internal::null_index);

		std::vector<index_t> swapped = std::ranges::to<std::vector>(order);
		std::swap(swapped[a], swapped[b]);
		return swapped;
	}

	void Schedule::local_search(const size_t max_iterations)
	{
		using namespace sl::_internal;
		float target_makespan = makespan();
		float target_tardiness = tardiness();
		m_schedule_graph->update();
		std::unique_ptr<ScheduleGraph> best_graph = std::make_unique<ScheduleGraph>(*m_schedule_graph);

		for (size_t i = 0; i < max_iterations; i++) {
			bool improvement = false;
			for (index_t stage = 0; stage < m_prod_line->stage_count(); stage++) {
				std::vector<index_t> order = best_graph->partial_order(stage);
				auto moves = best_graph->all_moves(stage);
				// auto moves = best_graph->all_moves(stage);
				for (const auto& [a, b] : moves) {
					auto new_order = order;
					std::swap(new_order[a], new_order[b]);
					std::unique_ptr<ScheduleGraph> new_graph = std::make_unique<ScheduleGraph>(reconstruct_graph(*best_graph, stage, std::move(new_order)));
					const float makespan = new_graph->makespan();
					const float tardiness = new_graph->tardiness();
					if (makespan < target_makespan) {
						SL_INFO("pass {}: improving move = [{}]({}, {})", i, stage, a, b);
						improvement = true;
						best_graph = std::move(new_graph);
						target_makespan = makespan;
						target_tardiness = tardiness;
					}
				}
			}

			if (!improvement) {
				SL_INFO("exiting local search after {} iteration{} - no improvement", i + 1, i > 0 ? "s" : "");
				break;
			}
		}
		SL_INFO("NEW MAKESPAN:  {}", target_makespan);
		SL_INFO("NEW TARDINESS: {}", target_tardiness);
		m_schedule_graph.swap(best_graph);
		dump_to_file_impl(*best_graph, "dev/exp_localsearch.yaml");
	}

} // namespace sl
