#include <schedulib/schedulib.hpp>
#include <schedulib/util/macros.hpp>


struct JobTestInput
{
	sl::time_t p;
	sl::time_t r;
	sl::time_t d;
	double w;
};


void test(const std::string_view test_name, sl::Schedule&& schedule, const std::string_view filename)
{
	std::println("{}: Cmax={}", test_name, schedule.makespan());
	std::println("{}: TWT={}", test_name, schedule.tardiness());
	const auto order = schedule.order();
	for (const sl::Job& job : order) {
		std::print("{}, ", job.name());
	}
	std::println();
	schedule.dump_to_file(filename);
}

#include <schedulib/schedule/stage-scheduler.hpp>

using namespace sl::_internal;

int main(const int argc, const char* const argv[])
{	
	sl::_internal::GlobalLogger::set_level(sl::_internal::LogLevel::Debug);
	if (argc == 2) {
		// sl::options::max_threads = std::thread::hardware_concurrency() / 2;
		std::chrono::high_resolution_clock clock;
		const auto start = clock.now();
		std::filesystem::path path = argv[1];
		auto solver = sl::load_from_file(std::move(path)).value();
		auto schedule = solver.bpss();
		SL_INFO("makespan: {}", schedule.makespan());
		SL_INFO("tardiness: {}", schedule.tardiness());
		// schedule.simulated_annealing(sl::Neighborhood::Adjacent, 1000, 5, 100.0, 0.95);
		// SL_DEBUG("N5");
		// schedule.tabu_search(sl::Neighborhood::N5, 10, 5, 7, 0, 1.0, 0.0);
		// SL_DEBUG("ICT");
		// schedule.tabu_search(sl::Neighborhood::ICT, 10, 5, 7, 0, 1.0, 0.0);
		// SL_DEBUG("HN5");
		// schedule.tabu_search(sl::Neighborhood::HybridN5, 10, 5, 7, 0, 1.0, 0.0);
		// SL_DEBUG("CT");
		// schedule.tabu_search(sl::Neighborhood::CT, 10, 5, 7, 0, 1.0, 0.0);
		// SL_DEBUG("ECET");
		// schedule.tabu_search(sl::Neighborhood::ECET, 10, 5, 7, 0, 1.0, 0.0);
		// SL_DEBUG("CE3P");
		// schedule.tabu_search(sl::Neighborhood::CE3P, 10, 5, 7, 0, 1.0, 0.0);

		SL_DEBUG("N5");
		schedule.simulated_annealing(sl::Neighborhood::N5, 10, 5, 15, 0.98, 0, 1.0, 0.0);
		SL_DEBUG("ICT");
		schedule.simulated_annealing(sl::Neighborhood::ICT, 10, 5, 15, 0.98, 0, 1.0, 0.0);
		SL_DEBUG("HN5");
		schedule.simulated_annealing(sl::Neighborhood::HybridN5, 10, 5, 15, 0.98, 0, 1.0, 0.0);
		SL_DEBUG("CT");
		schedule.simulated_annealing(sl::Neighborhood::CT, 10, 5, 15, 0.98, 0, 1.0, 0.0);
		SL_DEBUG("ECET");
		schedule.simulated_annealing(sl::Neighborhood::ECET, 10, 5, 15, 0.98, 0, 1.0, 0.0);
		SL_DEBUG("CE3P");
		schedule.simulated_annealing(sl::Neighborhood::CE3P, 10, 5, 15, 0.98, 0, 1.0, 0.0);
		const auto end = clock.now();
		SL_DEBUG("benchmark: {}", std::chrono::duration_cast<std::chrono::microseconds>(end - start).count());
		SL_INFO("makespan: {}", schedule.makespan());
		SL_INFO("tardiness: {}", schedule.tardiness());
		schedule.dump_to_file("graph.yaml");
		return 0;
	}

	std::vector<JobTestInput> test_input = {
		{ 16, 1,  30, 2 },
		{ 24, 5,  35, 2 },
		{ 20, 9,  60, 1 },
		{ 32, 7,  71, 2 },
		{ 28, 15, 27, 2 },
		{ 22, 6,  63, 1 },
	};

	std::vector<std::vector<time_t>> setup_times = {
		{ 4, 3, 2 },
		{ 2, 4, 2 },
		{ 3, 1, 4 },
		{ 1, 3, 1 },
		{ 4, 1, 2 },
		{ 2, 3, 3 },
	};

	sl::ProductionLine prod_line = sl::ProductionLine(std::vector<sl::Stage>{
		sl::Stage("Stage 1", std::vector<sl::Machine>{
			sl::Machine("M1", 4.0)
		}),
		sl::Stage("Stage 2", std::vector<sl::Machine>{
			sl::Machine("M2", 1.0),
				sl::Machine("M3", 1.0)
		}),
		sl::Stage("Stage 3", std::vector<sl::Machine>{
			sl::Machine("M4", 4.0)
		}),
	});

	sl::JobBuffer job_buffer(prod_line.stage_count());
	for (size_t i = 0; i < test_input.size(); i++)
	{
		std::vector<sl::Task> tasks;
		for (size_t stage = 0; stage < prod_line.stage_count(); stage++) {
			tasks.emplace_back(stage, test_input[i].p, setup_times[i][stage]);
		}
		job_buffer.push(std::format("Job {}", i), test_input[i].r, test_input[i].d, std::move(tasks), test_input[i].w);
	}

	sl::FlexibleFlowShop ffshop(std::move(prod_line), std::move(job_buffer));
	// auto loaded = sl::load_from_file<sl::TomlSerializer>("dev/bpss.toml");
	// if (!loaded.has_value()) {
	// 	SL_ERROR("{}", loaded.error());
	// 	return 1;
	// }
	// sl::FlexibleFlowShop ffshop = loaded.value();

	ffshop.dump("dump.yaml");

	test("bpss", ffshop.bpss(2.0f), "dev/bpss.yaml");
	test("wspt", ffshop.wspt(), "dev/wspt.yaml");
	test("wlpt", ffshop.wlpt(), "dev/wlpt.yaml");
	test("edd", ffshop.edd(), "dev/edd.yaml");
	test("erd", ffshop.erd(), "dev/erd.yaml");
	test("rand", ffshop.random(std::mt19937{0}), "dev/rand.yaml");

	sl::Schedule schedule = ffshop.bpss(2, 2);
	schedule.local_search(sl::Neighborhood::Complete, 100, 10, 0.5f, 0.5f);
	SL_INFO("new makespan: {}", schedule.makespan());
	SL_INFO("new tardiness: {}", schedule.tardiness());
	schedule.dump_to_file("graph.yaml");
	// ffshop.erd().local_search(100);
}