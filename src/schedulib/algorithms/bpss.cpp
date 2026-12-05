#include <schedulib/flexible-flow-shop.hpp>

#include <algorithm>
#include <ranges>
#include <cmath>
#include <queue>

#include <schedulib/util/macros.hpp>
#include <schedulib/schedule/stage-scheduler.hpp>
#include <schedulib/schedule/bpss-params.hpp>

namespace sl {

	namespace _internal {
		BPSSParams compute_parameters(const FlexibleFlowShop& solver, const double initial_makespan_estimate) {
			const auto& jobs = solver.jobs();
			const auto& stages = solver.production_line().stages();
			time_t avg_s = 0.0;
			time_t avg_p = 0.0;
			for (size_t i = 0; i < stages.size(); i++) {
				const double avg_machine_speed = stages[i].avg_machine_speed();
				for (const Job& job : jobs) {
					avg_s += job[i].setup_time();
					avg_p += job[i].processing_time() / avg_machine_speed;
				}
			}
			const double makespan_estimate = initial_makespan_estimate + ((avg_p + avg_s) * stages.size());
			SL_ASSERT(makespan_estimate > 0.0);
			const double avg_due_date = std::ranges::fold_left(jobs, 0, [](const double total, const Job& job) -> double { return total + job.due_date(); }) / static_cast<double>(jobs.size());
			[[maybe_unused]] const double due_tightness_factor = 1.0 - avg_due_date / makespan_estimate;
			const double max_due_date = std::ranges::max(jobs | std::views::transform([](const Job& job) -> double { return job.due_date(); }));
			const double min_due_date = std::ranges::min(jobs | std::views::transform([](const Job& job) -> double { return job.due_date(); }));
			const double due_range_factor = (max_due_date - min_due_date) / makespan_estimate;
			avg_s /= jobs.size() * stages.size();
			avg_p /= jobs.size() * stages.size();
			[[maybe_unused]] const double setup_severity_factor = avg_s / avg_p;

			return BPSSParams {
				.K1 = due_range_factor < 0.5 ? 4.5 + due_range_factor : 6.0 - 2 * due_range_factor,
				// .K2 = 0.0, // ATC yields better results than ATCS
				.K2 = due_tightness_factor / (2 * std::sqrt(setup_severity_factor)),
			};
		}
	}

	double atcs_index(const Job& job, const index_t stage_index, const time_t setup_time, const time_t current_time, const time_t bottleneck_due_date, const double machine_speed, const double avg_p, const double avg_s, const double K1, const double K2)
	{
		const double wspt = job.weight() / (setup_time + job[stage_index].processing_time() / machine_speed);
		const double tardiness_cost = 
			(SL_FLOAT_EQ(K1, 0) || SL_FLOAT_EQ(avg_p, 0)) 
			? 0 
			: static_cast<double>(std::max(bottleneck_due_date - (job[stage_index].processing_time() / machine_speed) - current_time, static_cast<time_t>(0))) / static_cast<double>(K1 * avg_p);
		// due to the current setup time model we incorporated setup_time into wspt rule
		const double setup_cost = 
			(SL_FLOAT_EQ(K2, 0) || SL_FLOAT_EQ(avg_s, 0)) 
			? 0 
			: static_cast<double>(setup_time) / static_cast<double>(K2 * avg_s);

		const double atcs = wspt * std::exp(-tardiness_cost) * std::exp(-setup_cost);
		return atcs;
	}

	Schedule FlexibleFlowShop::bpss(const double safety_factor, std::optional<double> K1, std::optional<double> K2) const
	{
		using namespace _internal;

		// these represent the indicies of the jobs vector
		std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs->size()));

		if (m_prod_line->stage_count() == 0) {
			return Schedule{ m_prod_line, m_jobs, {} };
		} else if (m_jobs->empty()) {
			return Schedule{ m_prod_line, m_jobs, job_indicies };
		}

		// const ProductionLine& prod_line = *m_prod_line;
		const std::vector<Job>& jobs = *m_jobs;

		// compute K1, K2 if not overriden
		if (!K1.has_value() || !K2.has_value()) {
			const BPSSParams parameters = compute_parameters(*this, wspt().makespan());
			if (!K1.has_value()) { K1 = parameters.K1; }
			if (!K2.has_value()) { K2 = parameters.K2; }
		}
		SL_DEBUG("K1={}, K2={}", K1.value(), K2.value());

		// sort jobs by release dates;
		std::ranges::stable_sort(job_indicies, [&jobs](const size_t left, const size_t right) -> bool {
			return jobs.at(left).release_date() < jobs.at(right).release_date();
		});

		// STEP I: bottleneck identification
		const auto _bottleneck_candidate = get_bottleneck_index();
		if (!_bottleneck_candidate) {
			SL_INTERNAL_ERROR("BPSS: Failed to determine bottleneck. Aborting: {}", _bottleneck_candidate.error());
			return Schedule{ m_prod_line, m_jobs, job_indicies };
		}
		const index_t bottleneck_index = _bottleneck_candidate.value();
		SL_DEBUG("bpss: bottleneck = '{}'", m_prod_line->at(bottleneck_index).name());

		// STEP II: bottleneck release/due calculation
		std::vector<time_t> bottleneck_release(job_indicies.size(), 0);
		std::vector<time_t> bottleneck_due(job_indicies.size(), 0);

		for (const index_t j : job_indicies) {
			bottleneck_release[j] = jobs[j].release_date();
			bottleneck_due[j] = jobs[j].due_date();
		}

		for (const index_t j : job_indicies) {
			for (size_t i = 0; i < bottleneck_index; i++) {
				bottleneck_release[j] += (jobs[j][i].processing_time() / m_prod_line->at(i).avg_machine_speed()) * safety_factor;
			}
		}

		for (const index_t j : job_indicies) {
			for (size_t i = stage_count() - 1; i > bottleneck_index && i != static_cast<size_t>(-1); i--) {
				bottleneck_due[j] -= (jobs[j][i].processing_time() / m_prod_line->at(i).avg_machine_speed()) * safety_factor;
			}
		}

		// STEP III: determine machine priority

		// STEP IV: ATCS schedule
		const Stage& bottleneck_stage = m_prod_line->at(bottleneck_index);
		const double avg_machine_speed = bottleneck_stage.avg_machine_speed();

		StageScheduler stage_scheduler(bottleneck_stage, bottleneck_index, jobs);
		std::vector<double> atcs_values(job_indicies.size(), 0.0); // index relative to job

		for (size_t i = 0; i < job_indicies.size(); i++) {
			// already scheduled jobs will be placed at the front of the job_indicies vector
			// that's why we only update jobs i..n-1

			time_t avg_setup_time = 0.0;
			time_t avg_processing_time = 0.0;
			for (size_t j = i; j < job_indicies.size(); j++) {
				const Job& job = jobs[job_indicies[j]];
				avg_setup_time += job[bottleneck_index].setup_time();
				avg_processing_time += job[bottleneck_index].processing_time() / avg_machine_speed;
			}

			// technically we should also account for the # of jobs in the family
			// but we do not know the order yet, so we overestimate it 
			avg_setup_time /= static_cast<time_t>(jobs.size() - i);
			avg_processing_time /= static_cast<time_t>(jobs.size() - i);

			for (size_t j = i; j < job_indicies.size(); j++) {
				const index_t job_index = job_indicies[j];
				const Job& job = jobs[job_index];

				time_t s = 
					(stage_scheduler.best_available(job_index) != null_index)
					? Job::setup_time(jobs[job_indicies[stage_scheduler.best_available(job_index)]], job, bottleneck_index)
					: Job::setup_time(job, bottleneck_index);
					// : job[bottleneck_index].setup_time();

				// const time_t gap = 
				// 	(stage_scheduler.last_scheduled() != null_index)
				// 	? std::max(stage_scheduler.current_time(), bottleneck_release[job_indicies[j]]) - stage_scheduler.current_time()
				// 	: 0;

				// s = std::max(s - gap, static_cast<time_t>(0));
			
				const time_t time = std::min(
					std::max(bottleneck_release[job_index], stage_scheduler.current_time()) + s + job[bottleneck_index].processing_time() / avg_machine_speed, 
					job.release_date()
				);

				atcs_values[job_indicies[j]] = atcs_index(job, bottleneck_index, s, time, bottleneck_due[job_index], avg_machine_speed, avg_processing_time, avg_setup_time, *K1, *K2);
			}

			std::sort(job_indicies.begin() + i, job_indicies.end(), [&atcs_values](const index_t left, const index_t right) -> bool {
				return atcs_values[left] > atcs_values[right];
			});

			const index_t selected_job_index = job_indicies[i];
			auto schedule_result = stage_scheduler.schedule_job(selected_job_index, bottleneck_release[selected_job_index]);
			if (!schedule_result) {
				SL_INTERNAL_ERROR("BPSS: {}. Aborting", schedule_result.error());
				return Schedule{ m_prod_line, m_jobs, job_indicies };
			}
		}

		return Schedule{ m_prod_line, m_jobs, job_indicies };
	}

} // namespace sl
