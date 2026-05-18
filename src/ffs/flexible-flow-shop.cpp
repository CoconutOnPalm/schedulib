#include <ffs/flexible-flow-shop.hpp>

#include <algorithm>
#include <ranges>
#include <assert.h>

#include <ffs/util/macros.hpp>


namespace ffs
{

	FlexibleFlowShop::FlexibleFlowShop(const ProductionLine& production_line)
		: m_prod_line(production_line)
	{
	}

	FlexibleFlowShop::FlexibleFlowShop(ProductionLine&& production_line)
		: m_prod_line(std::move(production_line))
	{
	}


    const ProductionLine& FlexibleFlowShop::production_line() const
    {
		return m_prod_line;
	}


	void FlexibleFlowShop::add_job(const Job& job)
	{
		FFS_ASSERT(job.tasks().size() == stage_count());
		m_jobs.emplace_back(job);
	}

	void FlexibleFlowShop::add_job(Job&& job)
	{
		FFS_ASSERT(job.tasks().size() == stage_count());
		m_jobs.emplace_back(std::move(job));
	}

	Schedule FlexibleFlowShop::ffl_schedule()
	{
		// these represent the indicies of the m_jobs vector
		std::vector<size_t> job_indicies(job_count(), 0);
		for (size_t i = 0; i < job_count(); ++i) { 
			job_indicies[i] = i; 
		}

		// sort jobs by release dates;
		std::ranges::stable_sort(job_indicies, [this](const size_t left, const size_t right) -> bool {
			return m_jobs[left].release_date < m_jobs[right].release_date;
		});

		for (const size_t i : job_indicies) {
			std::println("{}", m_jobs[i].name);
		}

		return {};
	}




} // namespace ffs