#include <ffs/environment/flexible-flow-shop.hpp>

int main()
{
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

	ffs::Job job1("job 1", 1, 30, 2);
	job1.add_task(16, 4);
	job1.add_task(16, 3);
	job1.add_task(16, 2);

	ffs::Job job2("job 2", 5, 35, 2);
	job2.add_task(24, 2);
	job2.add_task(24, 4);
	job2.add_task(24, 2);

	ffshop.add_job(std::move(job1));
	ffshop.add_job(std::move(job2));

	std::println("# jobs = {}", ffshop.job_count());

}