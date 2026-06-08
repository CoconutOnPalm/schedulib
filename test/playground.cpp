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

	sl::FlexibleFlowShop slhop(sl::ProductionLine(std::vector<sl::Stage>{
		sl::Stage("Stage 1", std::vector<sl::Machine>{ 
				sl::Machine("M1", 4.f)
			}
		), 
		sl::Stage("Stage 2", std::vector<sl::Machine>{ 
				sl::Machine("M2", 1.f),
				sl::Machine("M3", 1.f)
			}
		), 
		sl::Stage("Stage 3", std::vector<sl::Machine>{ 
				sl::Machine("M4", 4.f)
			}
		), 
	}));

	for (size_t i = 0; i < test_input.size(); i++)
	{
		sl::Job job(slhop.production_line(), std::format("Job {}", i), test_input[i].r, test_input[i].d, test_input[i].w);
		for (size_t stage = 0; stage < slhop.stage_count(); stage++) {
			job.add_task(stage, test_input[i].p, 0);
		}
		job.add_task(1000, 10, 4);
		slhop.add_job(std::move(job));
	}
	
	sl::Schedule schedule = slhop.bpss(2.f, 2.0f, 0.7f);
	std::println("Cmax={}", schedule.makespan());


	SL_INFO("is_release {}", sl::_internal::is_release);

	const std::string filename = "grantt.txt";
	SL_INFO("dumping to '{}'", filename);
	schedule.dump_to_file(filename);
}