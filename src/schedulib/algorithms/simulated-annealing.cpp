#include <schedulib/schedule/schedule.hpp>

#include <random>

#include <schedulib/util/options.hpp>

namespace sl
{
	static bool P(const double old_cost, const double new_cost, const double T, std::mt19937_64& rng) {
		const double p = std::exp(-(new_cost - old_cost) / T);
		if (p > 1.0) {
			return true;
		} else {
			std::bernoulli_distribution dist{p};
			return dist(rng);
		}
	}

	ImprovementDiagnostics Schedule::simulated_annealing(const Neighborhood neighborhood, const size_t max_iterations, const size_t stagnation_tolerance, const double initial_temperature, const double cooling_coefficient, size_t depth, const uint64_t rng_seed, const double tardiness_weight, const double makespan_weight)
	{
		using namespace sl::_internal;
		Normalized w_norm{tardiness_weight, makespan_weight};
		const auto cost = [this, &w_norm](const double tardiness, const double makespan) -> double {
			return tardiness * w_norm.a + makespan * w_norm.b;
		};

		if (depth == 0 || depth > m_prod_line->stage_count()) {
			depth = m_prod_line->stage_count();
		}

		ImprovementDiagnostics diagnostics {
			.ok = false,
			.improvement_count = 0,
			.iterations = 0,
		};

		if (float_invalid(initial_temperature)) {
			SL_ERROR("Simulated annealing: invalid initial temperature T={}", initial_temperature);
			return diagnostics;
		}
		if (float_invalid(cooling_coefficient) || cooling_coefficient <= 0.0 || cooling_coefficient >= 1.0) {
			SL_ERROR("Simulated annealing: invalid cooling coefficient c={}", cooling_coefficient);
			return diagnostics;
		}

		std::mt19937_64 rng{rng_seed};

		m_schedule_graph->update();
		const double entry_cost = cost(tardiness(), makespan());
		double lowest_cost = entry_cost;
		std::unique_ptr<ScheduleGraph> best_graph = std::make_unique<ScheduleGraph>(*m_schedule_graph);

		double T {initial_temperature}; // temperature

		for (size_t stage = 0; stage < m_prod_line->stage_count() && stage < depth; stage++) {
			SL_DEBUG("starting simulated annealing stage [{}]", stage);
			size_t stagnation = 0;
			const auto moves = best_graph->moves(stage, neighborhood);
			std::unique_ptr<ScheduleGraph> current_graph = std::make_unique<ScheduleGraph>(*best_graph);
			double current_cost = cost(current_graph->tardiness(), current_graph->makespan());
			std::uniform_int_distribution<size_t> select_move{0, moves.size() - 1};

			if (moves.empty()) {
				continue;
			}
			
			// for (size_t i = 0; i < max_iterations && T > 1.0; i++) {
			// 	SL_ASSERT(current_graph);
			// 	const auto move = moves[select_move(rng)];
			// 	auto order = current_graph->partial_order(stage);
			// 	std::swap(order[move.first], order[move.second]);
			// 	std::unique_ptr<ScheduleGraph> new_graph = std::make_unique<ScheduleGraph>(reconstruct_graph(*current_graph, stage, std::move(order)));
			// 	new_graph->update();
			// 	const double new_cost = cost(new_graph->tardiness(), new_graph->makespan());

			// 	if (new_cost < lowest_cost) {
			// 		stagnation = 0;
			// 		best_graph = std::move(new_graph);
			// 		current_graph = std::make_unique<ScheduleGraph>(*best_graph);
			// 		lowest_cost = new_cost;
			// 		current_cost = new_cost;
			// 		SL_DEBUG("improvement: cost={}", lowest_cost);
			// 	} else if (new_cost < current_cost) {
			// 		stagnation = 0;
			// 		current_graph = std::move(new_graph);
			// 		current_cost = new_cost;
			// 	} else {
			// 		stagnation++;
			// 		if (P(current_cost, new_cost, T, rng)) {
			// 			current_graph = std::move(new_graph);
			// 			current_cost = new_cost;
			// 		}
			// 	}

			// 	if (stagnation > stagnation_tolerance) {
			// 		break;
			// 	}

			// 	T *= cooling_coefficient;
			// }

			for (size_t i = 0; i < max_iterations; i++, diagnostics.iterations++) {
				SL_ASSERT(current_graph);
				const auto move = moves[select_move(rng)];
				auto order = current_graph->partial_order(stage);
				for (const auto& [a, b] : move.swaps) {
					std::swap(order[a], order[b]);
				}
				std::unique_ptr<ScheduleGraph> new_graph = std::make_unique<ScheduleGraph>(reconstruct_graph(*current_graph, stage, std::move(order)));
				new_graph->update();
				const double new_cost = cost(new_graph->tardiness(), new_graph->makespan());

				if (new_cost < lowest_cost) {
					stagnation = 0;
					best_graph = std::move(new_graph);
					current_graph = std::make_unique<ScheduleGraph>(*best_graph);
					lowest_cost = new_cost;
					current_cost = new_cost;
					diagnostics.improvement_count++;
					SL_DEBUG("improvement: cost={}", lowest_cost);
				} else if (new_cost < current_cost) {
					stagnation = 0;
					current_graph = std::move(new_graph);
					current_cost = new_cost;
				} else {
					stagnation++;
					if (P(current_cost, new_cost, T, rng)) {
						current_graph = std::move(new_graph);
						current_cost = new_cost;
					}
				}

				if (stagnation > stagnation_tolerance) {
					break;
				}

				T *= cooling_coefficient;
			}
		}

		m_schedule = best_graph->partial_order(0); // the order may change in the later stages, but ig it's better than just not updating it

		SL_DEBUG("NEW MAKESPAN:  {}", best_graph->makespan());
		SL_DEBUG("NEW TARDINESS: {}", best_graph->tardiness());
		dump_to_file_impl(*best_graph, "dev/exp_localsearch.yaml");
		replace_graph(std::move(best_graph));

		diagnostics.ok = true;
		return diagnostics;
	}

} // namespace sl
