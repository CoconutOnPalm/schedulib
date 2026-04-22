#include <ffs/environment/flexible-flow-shop.hpp>


struct JobTestInput
{
	ffs::time_t p;
	ffs::time_t r;
	ffs::time_t d;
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

	ffs::ProductionLine prod_line;
	ffs::FlexibleFlowShop ffshop(ffs::ProductionLine(std::vector<ffs::Stage>{
		ffs::Stage("Stage 1", std::vector<ffs::Machine>{ 
				ffs::Machine("M1", 4.f)
			}
		), 
		ffs::Stage("Stage 2", std::vector<ffs::Machine>{ 
				ffs::Machine("M2", 1.f),
				ffs::Machine("M3", 1.f)
			}
		), 
		ffs::Stage("Stage 3", std::vector<ffs::Machine>{ 
				ffs::Machine("M4", 4.f)
			}
		), 
	}));


	for (size_t i = 0; i < test_input.size(); i++)
	{
		ffs::Job job(std::format("Job {}", i + 1), test_input[i].r, test_input[i].d, test_input[i].w);
		for (size_t _ = 0; _ < ffshop.stage_count(); _++)
			job.add_task(test_input[i].p, 0);
		ffshop.add_job(std::move(job));
	}

	ffshop.ffl_schedule();
}