#include <schedulib/schedulib.hpp>
#include <schedulib/util/macros.hpp>


struct JobTestInput
{
	sl::time_t p;
	sl::time_t r;
	sl::time_t d;
	float w;
};


int main()
{
	std::vector<JobTestInput> test_input = {
		{ 16, 1,  30, 2 },
		{ 24, 5,  35, 2 },
		{ 20, 9,  60, 1 },
		{ 32, 7,  71, 2 },
		{ 28, 15, 27, 2 },
		{ 22, 6,  63, 1 },
	};

	std::vector<std::vector<time_t>> setup_times = {
		{ 4, 3, 3, 2 },
		{ 2, 4, 4, 2 },
		{ 3, 1, 1, 4 },
		{ 1, 3, 3, 1 },
		{ 4, 1, 1, 2 },
		{ 2, 3, 3, 3 },
	};

	sl::ProductionLine prod_line = sl::ProductionLine(std::vector<sl::Stage>{
		sl::Stage("Stage 1", std::vector<sl::Machine>{
			sl::Machine("M1", 4.f)
		}),
		sl::Stage("Stage 2", std::vector<sl::Machine>{
			sl::Machine("M2", 1.f),
				sl::Machine("M3", 1.f)
		}),
		sl::Stage("Stage 3", std::vector<sl::Machine>{
			sl::Machine("M4", 4.f)
		}),
	});

	sl::JobBuffer job_buffer(prod_line.stage_count());
	for (size_t i = 0; i < test_input.size(); i++)
	{
		sl::Job& job = job_buffer.push(std::format("Job {}", i), test_input[i].r, test_input[i].d, test_input[i].w);
		for (size_t stage = 0; stage < prod_line.stage_count(); stage++) {
			job.add_task(stage, test_input[i].p, setup_times[i][stage]);
		}
	}

	sl::FlexibleFlowShop ffshop(std::move(prod_line), std::move(job_buffer));

	sl::Schedule schedule = ffshop.bpss(2.f, 2.0f, 0.7f);
	std::println("Cmax={}", schedule.makespan());
	std::println("TWT={}", schedule.tardiness());

	const std::string filename = "dev/gantt.yaml";
	SL_INFO("dumping to '{}'", filename);
	schedule.dump_to_file(filename);
}