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

		const nnull_shared_ptr<const ProductionLine> m_prod_line;
		nnull_shared_ptr<const std::vector<Job>> m_jobs;

	public:

		FlexibleFlowShop(const ProductionLine& production_line, JobBuffer&& job_buffer);
		FlexibleFlowShop(ProductionLine&& production_line, JobBuffer&& job_buffer);
		FlexibleFlowShop(const std::shared_ptr<const ProductionLine> production_line, JobBuffer&& job_buffer);
		~FlexibleFlowShop() = default;

		const ProductionLine& production_line() const;

		size_t stage_count() const { return m_prod_line->stage_count(); }
		size_t job_count() const { return m_jobs->size(); }

		auto get_bottleneck() const -> std::expected<const Stage, Error>;

		Schedule bpss(const float safety_factor, const float K1) const;

	private:

		auto get_bottleneck_index() const -> std::expected<index_t, Error>;
		void warn_on_empty_input() const;

	};
	
} // namespace sl
