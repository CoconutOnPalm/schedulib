#include <schedulib/flexible-flow-shop.hpp>

#include <schedulib/util/macros.hpp>


namespace sl
{

	FlexibleFlowShop::FlexibleFlowShop(const ProductionLine& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(production_line))
		, m_jobs(std::make_shared<std::vector<Job>>(std::forward<std::vector<Job>>(job_buffer.move_jobs())))
	{}

	FlexibleFlowShop::FlexibleFlowShop(ProductionLine&& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(std::move(production_line)))
		, m_jobs(std::make_shared<std::vector<Job>>(std::forward<std::vector<Job>>(job_buffer.move_jobs())))
	{}

    FlexibleFlowShop::FlexibleFlowShop(const std::shared_ptr<const ProductionLine> production_line, JobBuffer&& job_buffer)
		: m_prod_line(production_line)
		, m_jobs(std::make_shared<std::vector<Job>>(std::forward<std::vector<Job>>(job_buffer.move_jobs())))
    {}


    const ProductionLine& FlexibleFlowShop::production_line() const
    {
		return *m_prod_line;
	}


	// void FlexibleFlowShop::add_job(const Job& job)
	// {
	// 	if (job.tasks().size() != stage_count()) {
	// 		SL_ERROR("job '{}' does not match the production line - invalid number of stages", job.name());
	// 		return;
	// 	}
	// 	m_jobs.emplace_back(job);
	// }

	// void FlexibleFlowShop::add_job(Job&& job)
	// {
	// 	if (job.tasks().size() != stage_count()) {
	// 		SL_ERROR("job '{}' does not match the production line - invalid number of stages", job.name());
	// 		return;
	// 	}
	// 	m_jobs.emplace_back(std::forward<Job>(job));
	// }

} // namespace sl