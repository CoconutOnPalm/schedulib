#include <nanobench.h>

#include <schedulib/schedulib.hpp>
#include <functional>

const std::filesystem::path dir = std::filesystem::path{__FILE__}.parent_path();

using namespace ankerl;

class ScheduleMock : public sl::Schedule {
public:

	ScheduleMock(const sl::Schedule& schedule)
		: sl::Schedule(schedule)
	{}
	~ScheduleMock() = default;

	sl::_internal::ScheduleGraph reconstruct_graph_mock(const sl::_internal::ScheduleGraph& base_graph, const sl::index_t start_stage, std::vector<sl::index_t>&& order) {
		return reconstruct_graph(base_graph, start_stage, std::move(order));
	}
};

void benchmark_heuristic_internals(nanobench::Bench& benchmark) {
	auto solver_opt = sl::load_from_file<sl::YamlSerializer>(dir / "example1.yaml");
	if (!solver_opt) {
		SL_ERROR("[benchmark] Could not load {}", "example1.yaml");
	}
	sl::FlexibleFlowShop solver = solver_opt.value();
	ScheduleMock schedule = solver.wspt();
	auto graph = schedule.__schedule_graph();
	graph.enable_caching(false);
	benchmark.run("ScheduleGraph::update", std::bind(&sl::_internal::ScheduleGraph::update, &graph));
	benchmark.run("Schedule::reconstruct_graph", [&]() {
		auto order = graph.partial_order(0);
		std::ranges::shuffle(order, std::mt19937_64{0});
		schedule.reconstruct_graph_mock(graph, 0, std::move(order));
	});
}

int main() {
	nanobench::Bench benchmark;
	benchmark_heuristic_internals(benchmark);
}
