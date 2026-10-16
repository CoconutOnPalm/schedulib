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

		const ProductionLine& production_line() const { return *m_prod_line; };
		const std::vector<Job>& jobs() const { return *m_jobs; };

		size_t stage_count() const { return m_prod_line->stage_count(); }
		size_t job_count() const { return m_jobs->size(); }

		auto get_bottleneck() const -> std::expected<const Stage, Error>;

		void dump(const std::filesystem::path& filename);

		[[nodiscard("schedule instance")]]
		Schedule bpss(const double safety_factor = 2.0, std::optional<double> K1 = std::nullopt, std::optional<double> K2 = std::nullopt) const;

		[[nodiscard("schedule instance")]]
		Schedule wspt() const;
		[[nodiscard("schedule instance")]]
		Schedule wlpt() const;
		[[nodiscard("schedule instance")]]
		Schedule edd() const;
		[[nodiscard("schedule instance")]]
		Schedule erd() const;

		template <class RandomEngine_T> 
		[[nodiscard("schedule instance")]]
		Schedule random(RandomEngine_T&& random_engine) const
		{
			std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs->size()));
			std::ranges::shuffle(job_indicies, std::forward<RandomEngine_T>(random_engine));
			return Schedule{ m_prod_line, m_jobs, job_indicies };
		}

		bool validate() const;

	private:

		auto get_bottleneck_index() const -> std::expected<index_t, Error>;
		bool validate_jobs() const;

	};
	
} // namespace sl
