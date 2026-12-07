#include <schedulib/schedulib.hpp>

int main() {
	// load from file or construct manually
	const auto solver = sl::load_from_file("test/samples/pinedo.yaml");
	if (!solver.has_value()) {
		std::println("Could not load the production environment");
		return 1;
	}

	if (!solver->validate()) {
		std::println("invalid environemnt");
		return 1;
	}

	// the environment can also be dumped to a file
	solver->dump("pinedo.yaml");

	// get the solution using a dispatching rule;
	sl::Schedule schedule = solver->bpss();
	
	// improve the solution
	schedule.tabu_search(sl::Neighborhood::N5, 1000, 10, 7);
	std::println("total weighted tardiness: {}", schedule.tardiness());
	std::println("makespan:                 {}", schedule.makespan());

	// dump the obtained schedule to a file
	schedule.dump_to_file("my-graph.yaml");
}
