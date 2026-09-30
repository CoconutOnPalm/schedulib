#include <schedulib/schedule/schedule.hpp>

#include <ranges>
#include <future>
#include <thread>

#include <BS_thread_pool.hpp>

#include <schedulib/util/options.hpp>

namespace sl
{
	Schedule& Schedule::local_search(const Neighborhood neighborhood, const size_t max_iterations, const size_t stagnation_tolerance, const float tardiness_weight, const float makespan_weight)
	{
		using namespace sl::_internal;
		Normalized w_norm{tardiness_weight, makespan_weight};
		const auto cost = [this, &w_norm](const float tardiness, const float makespan) -> float {
			return tardiness * w_norm.a + makespan * w_norm.b;
		};
		m_schedule_graph->update();
		float target_cost = cost(tardiness(), makespan());
		std::unique_ptr<ScheduleGraph> best_graph = std::make_unique<ScheduleGraph>(*m_schedule_graph);
		std::vector<std::pair<size_t, size_t>> tabu_list;

		std::mutex update_mutex;

		size_t stagnation = 0;
		for (size_t i = 0; i < max_iterations; i++) {
			bool improvement = false;
			SL_INFO("starting local search pass [{}]", i);
			for (index_t stage = 0; stage < m_prod_line->stage_count(); stage++) {
				const std::vector<index_t>& order = best_graph->partial_order(stage);
				std::unique_ptr<ScheduleGraph> best_iteration_graph = std::make_unique<ScheduleGraph>(*best_graph);
				auto moves = best_graph->moves(stage, neighborhood);
				std::vector<std::future<void>> threads;
				threads.reserve(moves.size());
				BS::thread_pool pool(options::max_threads);
				for (const auto& [a, b] : moves) {
					threads.emplace_back(pool.submit_task([&, a, b]() {
						auto new_order = order;
						std::swap(new_order[a], new_order[b]);
						std::unique_ptr<ScheduleGraph> new_graph = std::make_unique<ScheduleGraph>(reconstruct_graph(*best_graph, stage, std::move(new_order)));
						new_graph->update();
						const float new_cost = cost(new_graph->tardiness(), new_graph->makespan());
						std::lock_guard lock(update_mutex);
						if (new_cost < target_cost) {
							SL_DEBUG("pass {}: improving move = [{}]({}, {})", i, stage, a, b);
							improvement = true;
							best_iteration_graph = std::move(new_graph);
							target_cost = new_cost;
						}
					}));
				}
				pool.wait();
				best_graph = std::move(best_iteration_graph);
			}

			if (improvement) {
				stagnation = 0;
			} else if (++stagnation > stagnation_tolerance) {
				SL_DEBUG("exiting local search after {} iteration{} - no improvement", i + 1, i > 0 ? "s" : "");
				break;
			}
		}

		m_schedule = best_graph->partial_order(0); // the order may change in the later stages, but ig it's better than just not updating it
		
		// for (size_t i = 0; i < max_iterations; i++) {
		// 	auto moves = best_graph->moves(0, neighborhood);
		// 	std::vector<index_t> order = best_graph->partial_order(0);
		// 	bool improvement = false;
		// 	for (const auto& [a, b] : moves) {
		// 		auto new_order = order;
		// 		std::swap(new_order[a], new_order[b]);
		// 		// for (index_t stage = 0; stage < m_prod_line->stage_count(); stage++) {
		// 		std::unique_ptr<ScheduleGraph> new_graph = std::make_unique<ScheduleGraph>(reconstruct_graph(*best_graph, 0, std::move(new_order)));
		// 		// }
		// 		const float new_cost = cost(new_graph->tardiness(), new_graph->makespan());
		// 		if (new_cost < target_cost) {
		// 			improvement = true;
		// 			best_graph = std::move(new_graph);
		// 			target_cost = new_cost;
		// 		}
		// 	}

		// 	if (!improvement) {
		// 		SL_DEBUG("exiting local search after {} iteration{} - no improvement", i + 1, i > 0 ? "s" : "");
		// 		break;
		// 	}
		// }
		
		SL_DEBUG("NEW MAKESPAN:  {}", best_graph->makespan());
		SL_DEBUG("NEW TARDINESS: {}", best_graph->tardiness());
		dump_to_file_impl(*best_graph, "dev/exp_localsearch.yaml");
		replace_graph(std::move(best_graph));

		return *this;
	}

} // namespace sl
