#pragma once

#include <print>

#include "production-line/production-line.hpp"
#include "job/job.hpp"
#include "schedule/schedule.hpp"


namespace ffs
{
	
	class FlexibleFlowShop
	{
	private:

		const ProductionLine m_prod_line;
		std::vector<Job> m_jobs;

	public:

		FlexibleFlowShop(const ProductionLine& production_line);
		FlexibleFlowShop(ProductionLine&& production_line);
		~FlexibleFlowShop() = default;

		const ProductionLine& production_line() const;

		size_t stage_count() const { return m_prod_line.stage_count(); }
		size_t job_count() const { return m_jobs.size(); }

		void add_job(const Job& job);
		void add_job(Job&& job);

	// private:

		Schedule ffl_schedule();
	};
	
} // namespace ffs
