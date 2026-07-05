#pragma once

#include <print>
#include <memory>

#include "production-line/production-line.hpp"
#include "job/job-buffer.hpp"
#include "schedule/schedule.hpp"


namespace sl
{
	
	class FlexibleFlowShop
	{
	private:

		const std::shared_ptr<const ProductionLine> m_prod_line;
		// std::shared_ptr<std::vector<Job>> m_jobs = std::make_shared<std::vector<Job>>();
		const std::vector<Job> m_jobs;

	public:

		FlexibleFlowShop(const ProductionLine& production_line, JobBuffer&& job_buffer);
		FlexibleFlowShop(ProductionLine&& production_line, JobBuffer&& job_buffer);
		FlexibleFlowShop(const std::shared_ptr<const ProductionLine> production_line, JobBuffer&& job_buffer);
		~FlexibleFlowShop() = default;

		const ProductionLine& production_line() const;

		size_t stage_count() const { return m_prod_line->stage_count(); }
		size_t job_count() const { return m_jobs.size(); }

		// void add_job(const Job& job);
		// void add_job(Job&& job);

		Schedule bpss(const float safety_factor, const float K1, const float K2) const;

	private:

	};
	
} // namespace sl
