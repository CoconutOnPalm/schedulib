#include <schedulib/flexible-flow-shop.hpp>

namespace sl
{

	Schedule FlexibleFlowShop::wspt() const
	{
		std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs->size()));
		const auto& jobs = *m_jobs;
		std::vector<time_t> wspt_index(job_indicies.size(), 0.f);
		for (size_t i = 0; i < wspt_index.size(); i++) {
			wspt_index[i] = jobs[i].weight() / std::ranges::fold_left(
				jobs[i].tasks() | std::views::transform([](const Task& t) -> time_t { return t.processing_time(); }), 
				0.f, std::plus<time_t>{}
			);
		}
		std::ranges::stable_sort(job_indicies, [&wspt_index](const index_t left, const index_t right) -> bool {
			return wspt_index[left] > wspt_index[right];
		});
		return Schedule{ m_prod_line, m_jobs, job_indicies };
	}

	Schedule FlexibleFlowShop::wlpt() const
	{
		std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs->size()));
		const auto& jobs = *m_jobs;
		std::vector<time_t> wlpt_index(job_indicies.size(), 0.f);
		for (size_t i = 0; i < wlpt_index.size(); i++) {
			wlpt_index[i] = jobs[i].weight() * std::ranges::fold_left(
				jobs[i].tasks() | std::views::transform([](const Task& t) -> time_t { return t.processing_time(); }), 
				0.f, std::plus<time_t>{}
			);
		}
		std::ranges::stable_sort(job_indicies, [&wlpt_index](const index_t left, const index_t right) -> bool {
			return wlpt_index[left] > wlpt_index[right];
		});
		return Schedule{ m_prod_line, m_jobs, job_indicies };		
	}

	Schedule FlexibleFlowShop::edd() const 
	{
		std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs->size()));
		const auto& jobs = *m_jobs;
		std::ranges::stable_sort(job_indicies, [&jobs](const index_t left, const index_t right) -> bool {
			return jobs[left].due_date() < jobs[right].due_date();
		});
		return Schedule{ m_prod_line, m_jobs, job_indicies };
	}

	Schedule FlexibleFlowShop::erd() const 
	{
		std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs->size()));
		const auto& jobs = *m_jobs;
		std::ranges::stable_sort(job_indicies, [&jobs](const index_t left, const index_t right) -> bool {
			return jobs[left].release_date() < jobs[right].release_date();
		});
		return Schedule{ m_prod_line, m_jobs, job_indicies };
	}
	
} // namespace sl
