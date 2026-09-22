#pragma once

#include <print>
#include <memory>
#include <random>
#include <algorithm>
#include <filesystem>
#include <ranges>

#include "production-line/production-line.hpp"
#include "job/job-buffer.hpp"
#include "schedule/schedule.hpp"

namespace sl
{
	
	class FlexibleFlowShop
	{
	private:

		const nnull_shared_ptr<const ProductionLine> m_prod_line;
		const nnull_shared_ptr<const std::vector<Job>> m_jobs;

	public:

		FlexibleFlowShop(const ProductionLine& production_line, JobBuffer&& job_buffer);
		FlexibleFlowShop(ProductionLine&& production_line, JobBuffer&& job_buffer);
		FlexibleFlowShop(const std::shared_ptr<const ProductionLine> production_line, JobBuffer&& job_buffer);
		~FlexibleFlowShop() = default;

		const ProductionLine& production_line() const;

		size_t stage_count() const { return m_prod_line->stage_count(); }
		size_t job_count() const { return m_jobs->size(); }

		auto get_bottleneck() const -> std::expected<const Stage, Error>;

		void dump(std::filesystem::path&& filename);

		Schedule bpss(const float safety_factor, const float K1) const;

		Schedule wspt() const;
		Schedule wlpt() const;
		Schedule edd() const;
		Schedule erd() const;

		template <class RandomEngine_T> 
		Schedule random(RandomEngine_T&& random_engine) const
		{
			std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs->size()));
			std::ranges::shuffle(job_indicies, std::forward<RandomEngine_T>(random_engine));
			return Schedule{ m_prod_line, m_jobs, job_indicies };
		}

	private:

		auto get_bottleneck_index() const -> std::expected<index_t, Error>;
		void warn_on_empty_input() const;
		void validate_stages() const;

	};
	
} // namespace sl
