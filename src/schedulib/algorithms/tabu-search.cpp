#include <schedulib/schedule/schedule.hpp>

#include <ranges>
#include <future>
#include <thread>

#include <BS_thread_pool.hpp>

#include <schedulib/util/options.hpp>

namespace sl
{
	using order_t = std::vector<std::vector<index_t>>;

	class TabuList {
		std::vector<order_t> m_tabu_list;
		size_t m_pointer{0};
		size_t m_size{0};

	public:

		TabuList(const size_t tabu_size)
			: m_tabu_list(tabu_size, order_t{})
		{}

		void add(const order_t& graph_order) {
			SL_ASSERT(m_pointer < m_tabu_list.size());
			const size_t n = m_tabu_list.size();
			m_tabu_list[m_pointer] = graph_order;
			m_pointer = (m_pointer + 1) % n;
			m_size = std::min(m_size + 1, n);
		}

		bool contains(const order_t& graph_order, const size_t stage) {
			SL_ASSERT(m_size <= m_tabu_list.size());
			for (size_t i = 0; i < m_size; i++) {
				SL_ASSERT(stage < m_tabu_list[i].size());
				for (size_t s = 0; s <= stage; s++) {
					if (m_tabu_list[i][s] == graph_order[s]) {
						// SL_DEBUG("tabu hit");
						return true;
					}
				}
			}
			return false;
		}
	};

	ImprovementDiagnostics Schedule::tabu_search(const Neighborhood neighborhood, const size_t max_iterations, const size_t stagnation_tolerance, const size_t tabu_size, size_t depth, const double tardiness_weight, const double makespan_weight)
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
		
		m_schedule_graph->update();
		const double entry_cost = cost(tardiness(), makespan());
		double lowest_cost = entry_cost;
		std::unique_ptr<ScheduleGraph> best_graph = std::make_unique<ScheduleGraph>(*m_schedule_graph);
		std::unique_ptr<ScheduleGraph> best_iteration_graph = std::make_unique<ScheduleGraph>(*best_graph);

		std::mutex update_mutex;
		
		TabuList tabu_list{tabu_size};

		size_t stagnation = 0;
		for (size_t i = 0; i < max_iterations; i++, diagnostics.iterations++) {
			SL_DEBUG("starting tabu search iteration [{}]", i);
			double iteration_lowest_cost = std::numeric_limits<double>::max();

			for (index_t stage = 0; stage < m_prod_line->stage_count() && stage < depth; stage++) {
				double stage_lowest_cost = std::numeric_limits<double>::max();
				std::unique_ptr<ScheduleGraph> best_stage_graph;
				size_t best_index{null_index}; // enforce determinism
				SL_ASSERT(best_iteration_graph);
				const std::vector<index_t>& order = best_iteration_graph->partial_order(stage);
				auto moves = best_iteration_graph->moves(stage, neighborhood);
				
				std::vector<std::future<void>> threads;
				threads.reserve(moves.size());
				BS::thread_pool pool{std::min(options::max_threads, moves.size())};

				for (size_t index; const auto& move : moves) {
					threads.emplace_back(pool.submit_task([&, index, move]() -> void {
						auto new_order = order;
						for (const auto& [a, b] : move.swaps) {
							std::swap(new_order[a], new_order[b]);
						}
						std::unique_ptr<ScheduleGraph> new_graph = std::make_unique<ScheduleGraph>(reconstruct_graph(*best_iteration_graph, stage, std::move(new_order)));
						if (tabu_list.contains(new_graph->graph_order(), stage)) {
							return;
						}
						new_graph->update();
						const double new_cost = cost(new_graph->tardiness(), new_graph->makespan());
						std::lock_guard lock{update_mutex};
						if ((new_cost < stage_lowest_cost) || (new_cost == stage_lowest_cost && index < best_index)) {
							best_stage_graph = std::move(new_graph);
							stage_lowest_cost = new_cost;
							best_index = index;
							SL_DEBUG("improvement in stage [{}]", stage);
						}
					}));
					index++;
				}
				pool.wait();

				if (stage_lowest_cost < iteration_lowest_cost) {
					best_iteration_graph = std::move(best_stage_graph);
					iteration_lowest_cost = stage_lowest_cost;
				}
				SL_DEBUG("finished stage [{}]", stage);
			}

			tabu_list.add(best_iteration_graph->graph_order());

			if (iteration_lowest_cost < lowest_cost) {
				best_graph = std::make_unique<ScheduleGraph>(*best_iteration_graph);
				lowest_cost = iteration_lowest_cost;
				stagnation = 0;
				diagnostics.improvement_count++;
				SL_DEBUG("iteration [{}]: improvement", i);
			} else if (++stagnation > stagnation_tolerance) {
				SL_DEBUG("exiting local search after {} iteration{} - no improvement", i + 1, i > 0 ? "s" : "");
				break;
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
