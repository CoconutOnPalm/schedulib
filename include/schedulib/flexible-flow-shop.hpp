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
		std::vector<Job> m_jobs;

	public:

		FlexibleFlowShop(const ProductionLine& production_line);
		FlexibleFlowShop(ProductionLine&& production_line);
		FlexibleFlowShop(const std::shared_ptr<ProductionLine> production_line);
		~FlexibleFlowShop() = default;

		const ProductionLine& production_line() const;

		size_t stage_count() const { return m_prod_line->stage_count(); }
		size_t job_count() const { return m_jobs.size(); }

		void add_job(const Job& job);
		void add_job(Job&& job);

	// private:

		Schedule bpss(const float safety_factor, const float K1, const float K2) const;

	private:

		time_t setup_time(const Job& prev_job, const Job& this_job, const size_t stage_index) const;
	};
	
} // namespace sl
