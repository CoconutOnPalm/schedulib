#include <schedulib/schedule/schedule.hpp>

#include <ranges>
#include <future>
#include <thread>

#include <BS_thread_pool.hpp>

#include <schedulib/util/options.hpp>

namespace sl
{
	Schedule& Schedule::local_search(const Neighborhood neighborhood, const size_t max_iterations, const size_t stagnation_tolerance, size_t depth, const double tardiness_weight, const double makespan_weight)
	{
		using namespace sl::_internal;
		Normalized w_norm{tardiness_weight, makespan_weight};
		const auto cost = [this, &w_norm](const double tardiness, const double makespan) -> double {
			return tardiness * w_norm.a + makespan * w_norm.b;
		};

		if (depth == 0 || depth > m_prod_line->stage_count()) {
			depth = m_prod_line->stage_count();
		}

		m_schedule_graph->update();
		const double entry_cost = cost(tardiness(), makespan());
		double lowest_cost = entry_cost;
		std::unique_ptr<ScheduleGraph> best_graph = std::make_unique<ScheduleGraph>(*m_schedule_graph);
		std::unique_ptr<ScheduleGraph> best_iteration_graph = std::make_unique<ScheduleGraph>(*best_graph);

		std::mutex update_mutex;

		size_t stagnation = 0;
		for (size_t i = 0; i < max_iterations; i++) {
			SL_DEBUG("starting tabu search iteration [{}]", i);
			// bool improvement = false;
			double iteration_lowest_cost = std::numeric_limits<double>::max();

			for (index_t stage = 0; stage < m_prod_line->stage_count() && stage < depth; stage++) {
				double stage_lowest_cost = std::numeric_limits<double>::max();
				std::unique_ptr<ScheduleGraph> best_stage_graph;
				SL_ASSERT(best_iteration_graph);
				const std::vector<index_t>& order = best_iteration_graph->partial_order(stage);
				auto moves = best_iteration_graph->moves(stage, neighborhood);
				
				std::vector<std::future<std::unique_ptr<ScheduleGraph>>> threads;
				threads.reserve(moves.size());
				BS::thread_pool pool{options::max_threads};

				for (const auto& [a, b] : moves) {
					threads.emplace_back(pool.submit_task([&, a, b]() -> std::unique_ptr<ScheduleGraph> {
						auto new_order = order;
						std::swap(new_order[a], new_order[b]);
						std::unique_ptr<ScheduleGraph> new_graph = std::make_unique<ScheduleGraph>(reconstruct_graph(*best_iteration_graph, stage, std::move(new_order)));
						new_graph->update();
						return new_graph;
					}));
				}
				pool.wait();

				for (auto& future : threads) {
					std::unique_ptr<ScheduleGraph> graph = future.get();
					if (!graph) { continue; }
					const double new_cost = cost(graph->tardiness(), graph->makespan());
					if (new_cost < stage_lowest_cost) {
						best_stage_graph = std::move(graph);
						stage_lowest_cost = new_cost;
						// SL_DEBUG("improvement in stage [{}]", stage);
					}
				};

				if (stage_lowest_cost < iteration_lowest_cost) {
					best_iteration_graph = std::move(best_stage_graph);
					iteration_lowest_cost = stage_lowest_cost;
				}
			}

			if (iteration_lowest_cost < lowest_cost) {
				best_graph = std::make_unique<ScheduleGraph>(*best_iteration_graph);
				lowest_cost = iteration_lowest_cost;
				stagnation = 0;
				SL_DEBUG("iteration [{}]: improvement", i);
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
		// 		const double new_cost = cost(new_graph->tardiness(), new_graph->makespan());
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
