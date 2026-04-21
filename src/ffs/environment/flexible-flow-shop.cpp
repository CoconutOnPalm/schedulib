#include <ffs/environment/flexible-flow-shop.hpp>

#include <assert.h>


namespace ffs
{
	
	FlexibleFlowShop::FlexibleFlowShop(const ProductionLine& production_line)
		: m_prod_line(production_line)
	{}

	FlexibleFlowShop::FlexibleFlowShop(ProductionLine&& production_line)
		: m_prod_line(std::move(production_line))
	{}
	
	void FlexibleFlowShop::add_job(const Job& job)
	{	
		assert(job.tasks().size() == stage_count());
		m_jobs.emplace_back(job);
	}

    void FlexibleFlowShop::add_job(Job&& job)
    {
		assert(job.tasks().size() == stage_count());
		m_jobs.emplace_back(std::move(job));
    }


} // namespace ffs