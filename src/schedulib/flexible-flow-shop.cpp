#include <schedulib/flexible-flow-shop.hpp>

#include <algorithm>
#include <ranges>
#include <assert.h>

#include <schedulib/util/macros.hpp>


namespace sl
{

	FlexibleFlowShop::FlexibleFlowShop(const ProductionLine& production_line)
		: m_prod_line(std::make_shared<ProductionLine>(production_line))
	{}

	FlexibleFlowShop::FlexibleFlowShop(ProductionLine&& production_line)
		: m_prod_line(std::make_shared<ProductionLine>(std::move(production_line)))
	{}

    FlexibleFlowShop::FlexibleFlowShop(const std::shared_ptr<ProductionLine> production_line)
		: m_prod_line(production_line)
    {}


    const ProductionLine& FlexibleFlowShop::production_line() const
    {
		return *m_prod_line;
	}


	bool FlexibleFlowShop::add_job(const Job& job)
	{
		if (job.tasks().size() != stage_count()) {
			SL_ERROR("job '{}' does not match the production line - invalid number of stages", job.name);
			return false;
		}
		const bool inserted = m_jobs.emplace(m_next_available_job_index, job).second;
		m_next_available_job_index++;
		return inserted;
	}

	bool FlexibleFlowShop::add_job(Job&& job)
	{
		if (job.tasks().size() != stage_count()) {
			SL_ERROR("job '{}' does not match the production line - invalid number of stages", job.name);
			return false;
		}
		const bool inserted = m_jobs.emplace(m_next_available_job_index, std::move(job)).second;
		m_next_available_job_index++;
		return inserted;
	}

	Schedule FlexibleFlowShop::ffl_schedule()
	{
		// these represent the indicies of the jobs vector
		std::vector<size_t> job_indicies(job_count(), 0);
		for (size_t i = 0; i < job_count(); ++i) { 
			job_indicies[i] = i; 
		}

		// sort jobs by release dates;
		std::ranges::stable_sort(job_indicies, [this](const size_t left, const size_t right) -> bool {
			return m_jobs.at(left).release_date < m_jobs.at(right).release_date;
		});

		for (const size_t i : job_indicies) {
			std::println("{}", m_jobs.at(i).name);
		}

		return Schedule{m_prod_line, m_jobs, job_indicies};
	}




} // namespace sl