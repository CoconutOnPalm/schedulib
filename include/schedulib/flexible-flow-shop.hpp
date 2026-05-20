#pragma once

#include <print>
#include <memory>

#include "production-line/production-line.hpp"
#include "job/job.hpp"
#include "schedule/schedule.hpp"


namespace sl
{
	
	class FlexibleFlowShop
	{
	private:

		const std::shared_ptr<const ProductionLine> m_prod_line;
		// std::shared_ptr<std::vector<Job>> m_jobs = std::make_shared<std::vector<Job>>();
		std::unordered_map<index_t, Job> m_jobs;
		index_t m_next_available_job_index {0};

	public:

		FlexibleFlowShop(const ProductionLine& production_line);
		FlexibleFlowShop(ProductionLine&& production_line);
		FlexibleFlowShop(const std::shared_ptr<ProductionLine> production_line);
		~FlexibleFlowShop() = default;

		const ProductionLine& production_line() const;

		size_t stage_count() const { return m_prod_line->stage_count(); }
		size_t job_count() const { return m_jobs.size(); }

		bool add_job(const Job& job);
		bool add_job(Job&& job);

	// private:

		Schedule ffl_schedule();
	};
	
} // namespace sl
