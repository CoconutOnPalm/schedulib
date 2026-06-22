#include <schedulib/flexible-flow-shop.hpp>

#include <algorithm>
#include <ranges>
#include <cmath>
#include <queue>

#include <schedulib/util/macros.hpp>
#include <schedulib/schedule/stage-scheduler.hpp>


namespace sl
{

	index_t determine_bottleneck(const std::span<const Job> jobs, const ProductionLine& production_line)
	{
		time_t max_p = 0;
		index_t max_p_stage = 0;
		for (size_t i = 0; i < production_line.stage_count(); i++) {
			const Stage& stage = production_line[i];

			time_t processing_time = 0;
			for (const Job& job : jobs) {
				processing_time += job[i].processing_time();
			}

			const time_t total_processing_time = processing_time / stage.avg_machine_speed();

			if (total_processing_time >= max_p) {
				max_p = total_processing_time;
				max_p_stage = i;
			}
		}

		return max_p_stage;
	}

	// std::vector<time_t> bottleneck_release_dates(const std::vector<index_t>& job_indicies, const std::vector<Job>& jobs, const std::shared_ptr<const ProductionLine> m_prod_line, const index_t bottleneck_index, const float safety_factor)
	// {
	// 	std::vector<time_t> brd(jobs.size(), 0);

	// 	// preload
	// 	for (const index_t j : job_indicies) {
	// 		brd[j] = jobs[j].release_date;
	// 	}

	// 	// compute
	// 	for (const index_t j : job_indicies) {
	// 		for (size_t i = 0; i < bottleneck_index; i++) {
	// 			const float avg_machine_speed = m_prod_line->at(i).avg_machine_speed();
	// 			brd[j] += (jobs[j][i].processing_time() / avg_machine_speed) * safety_factor;
	// 		}
	// 	}

	// 	return brd;
	// }

	// std::vector<time_t> bottleneck_due_dates(const std::vector<index_t>& job_indicies, const std::vector<Job>& jobs, const std::shared_ptr<const ProductionLine> m_prod_line, const index_t bottleneck_index, const float safety_factor, const size_t stage_count)
	// {
	// 	std::vector<time_t> brd(jobs.size(), 0);

	// 	// preload
	// 	for (const index_t j : job_indicies) {
	// 		brd[j] = jobs[j].due_date;
	// 	}

	// 	// compute
	// 	for (const size_t j : job_indicies) {
	// 		for (index_t i = stage_count - 1; i != static_cast<index_t>(bottleneck_index - 1); i--) {
	// 			const float avg_machine_speed = m_prod_line->at(i).avg_machine_speed();
	// 			brd[j] -= (jobs[j][i].processing_time() / avg_machine_speed) * safety_factor;
	// 		}
	// 	}

	// 	return brd;
	// }


	float atcs_index(const Job& job, const index_t stage_index, const time_t setup_time, const time_t current_time, const time_t bottleneck_due_date, const float machine_speed, const float avg_p, const float avg_s, const float K1, const float K2)
	{
		const double wspt = job.weight / (setup_time + job[stage_index].processing_time() / machine_speed);
		const double tardiness_cost = 
			(SL_FLOAT_EQ(K1, 0) || SL_FLOAT_EQ(avg_p, 0)) 
			? 0 
			: static_cast<double>(std::max(bottleneck_due_date - (job[stage_index].processing_time() / machine_speed) - current_time, static_cast<time_t>(0))) / static_cast<double>(K1 * avg_p);
		// due to the current setup time model we incorporated setup_time into wspt rule
		const double setup_cost = 0;
			// (SL_FLOAT_EQ(K2, 0) || SL_FLOAT_EQ(avg_s, 0)) 
			// ? 0 
			// : static_cast<double>(setup_time) / static_cast<double>(K2 * avg_s);

		SL_INFO("\twspt={}, tc={}, sc={}", wspt, tardiness_cost, setup_cost);
		const float atcs =  wspt * std::exp(-tardiness_cost) * std::exp(-setup_cost);
		SL_INFO("\tatcs={}", atcs);
		return atcs;
	}


	Schedule FlexibleFlowShop::bpss(const float safety_factor, const float K1, const float K2) const
	{
		using namespace _internal;

		const ProductionLine& prod_line = *m_prod_line;

		// these represent the indicies of the jobs vector
		std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs.size()));

		// sort jobs by release dates;
		std::ranges::stable_sort(job_indicies, [this](const size_t left, const size_t right) -> bool {
			return m_jobs.at(left).release_date < m_jobs.at(right).release_date;
			});

		// STEP I: bottleneck identification
		const index_t bottleneck_index = determine_bottleneck(m_jobs, prod_line);

		// STEP II: bottleneck release/due calculation
		std::vector<time_t> bottleneck_release(job_indicies.size(), 0);
		std::vector<time_t> bottleneck_due(job_indicies.size(), 0);

		for (const index_t j : job_indicies) {
			bottleneck_release[j] = m_jobs[j].release_date;
			bottleneck_due[j] = m_jobs[j].due_date;
		}

		for (const index_t j : job_indicies) {
			for (size_t i = 0; i < bottleneck_index; i++) {
				bottleneck_release[j] += (m_jobs[j][i].processing_time() / m_prod_line->at(i).avg_machine_speed()) * safety_factor;
			}
		}

		for (const index_t j : job_indicies) {
			for (size_t i = stage_count() - 1; i > bottleneck_index && i != static_cast<size_t>(-1); i--) {
				bottleneck_due[j] -= (m_jobs[j][i].processing_time() / m_prod_line->at(i).avg_machine_speed()) * safety_factor;
			}
		}


		// for (const index_t i : job_indicies) {
		// 	std::println("br: job='{}', r={}", m_jobs[i].name, bottleneck_release[i]);
		// }


		// for (const index_t i : job_indicies) {
		// 	std::println("bd: job='{}', r={}", m_jobs[i].name, bottleneck_due[i]);
		// }

		// STEP III: determine machine priority
		// TODO: implement - look into machine_cmp (below)

		// STEP IV: ATCS schedule
		const Stage& bottleneck_stage = m_prod_line->at(bottleneck_index);
		const float avg_machine_speed = bottleneck_stage.avg_machine_speed();

		StageScheduler stage_scheduler(bottleneck_stage, bottleneck_index, &m_jobs);
		std::vector<float> atcs_values(job_indicies.size(), 0.f); // index relative to job

		for (size_t i = 0; i < job_indicies.size(); i++) {
			// already scheduled jobs will be placed at the front of the job_indicies vector
			// that's why we only update jobs i..n-1

			time_t avg_setup_time = 0.f;
			time_t avg_processing_time = 0.f;
			for (size_t j = i; j < job_indicies.size(); j++) {
				const Job& job = m_jobs[job_indicies[j]];
				avg_setup_time += job[bottleneck_index].setup_time();
				avg_processing_time += job[bottleneck_index].processing_time() / avg_machine_speed;
			}

			// technically we should also account for the # of jobs in the family
			// but we do not know the order yet, so we overestimate it 
			avg_setup_time /= static_cast<time_t>(m_jobs.size() - i);
			avg_processing_time /= static_cast<time_t>(m_jobs.size() - i);

			SL_INFO("avgp={}, avgs={}", avg_processing_time, avg_setup_time);

			for (size_t j = i; j < job_indicies.size(); j++) {
				const index_t job_index = job_indicies[j];
				const Job& job = m_jobs[job_index];

				std::println("==== JOB={} ====", job.name);
				SL_INFO("\tcurrent time={}", stage_scheduler.current_time());
				time_t s = 
					(stage_scheduler.last_scheduled() != null_index)
					? Job::setup_time(m_jobs[job_indicies[stage_scheduler.last_scheduled()]], job, bottleneck_index)
					: Job::setup_time(job, bottleneck_index);
					// : job[bottleneck_index].setup_time();

				// const time_t gap = 
				// 	(stage_scheduler.last_scheduled() != null_index)
				// 	? std::max(stage_scheduler.current_time(), bottleneck_release[job_indicies[j]]) - stage_scheduler.current_time()
				// 	: 0;

				// s = std::max(s - gap, static_cast<time_t>(0));
			
				const time_t time = 
					std::max(bottleneck_release[job_index], stage_scheduler.current_time())
					+ s + job[bottleneck_index].processing_time() / avg_machine_speed;

				SL_INFO("\ts={}, t={}", s, time);
				atcs_values[job_indicies[j]] = atcs_index(job, bottleneck_index, s, time, bottleneck_due[job_index], avg_machine_speed, avg_processing_time, avg_setup_time, K1, K2);
			}

			std::sort(job_indicies.begin() + i, job_indicies.end(), [&atcs_values](const index_t left, const index_t right) -> bool {
				return atcs_values[left] > atcs_values[right];
			});

			const index_t selected_job_index = job_indicies[i];
			stage_scheduler.schedule_job(selected_job_index, bottleneck_release[selected_job_index]);

			std::println("selected={}", m_jobs[selected_job_index]);
			std::println("iteration {} jobs:", i);
			for (const index_t j : job_indicies) { std::print("{}, ", m_jobs[j].name); }
			std::println();
			std::println("iteration {} atcs:", i);
			for (const index_t i : job_indicies) { std::println("[{}]: atcs={}", m_jobs[i], atcs_values[i]); }
			std::println();
		}

		// job_indicies = {0, 1, 3, 4, 5, 2};
		return Schedule{ m_prod_line, m_jobs, job_indicies };
	}

} // namespace sl
