#include <schedulib/flexible-flow-shop.hpp>

#include <algorithm>
#include <ranges>
#include <cmath>
#include <queue>

#include <schedulib/util/macros.hpp>


namespace sl
{
	size_t determine_bottleneck(const std::span<const Job> jobs, const ProductionLine& production_line)
	{
		time_t max_p = 0;
		size_t max_p_stage = 0;
		for (size_t i = 0; i < production_line.stage_count(); i++) {
			const Stage& stage = production_line[i];

			time_t processing_time = 0;
			for (const Job& job : jobs) {
				processing_time += job[i].processing_time();
			}

			const time_t total_processing_time = processing_time / stage.throughput();

			if (total_processing_time >= max_p) {
				max_p = total_processing_time;
				max_p_stage = i;
			}
		}

		return max_p_stage;
	}

	std::vector<time_t> bottleneck_release_dates(const std::vector<size_t>& job_indicies, const std::vector<Job>& jobs, const Stage& bottleneck, const size_t bottleneck_index, const float safety_factor) 
	{
		std::vector<time_t> brd(jobs.size(), 0);
		
		// preload
		for (const size_t j : job_indicies) {
			brd[j] = jobs[j].release_date;
		}

		// compute
		for (const size_t j : job_indicies) {
			for (size_t i = 0; i < bottleneck_index; i++) {
				brd[j] += (jobs[j][i].processing_time() / bottleneck.avg_throughput()) * safety_factor;
			}
		}

		return brd;
	}

	std::vector<time_t> bottleneck_due_dates(const std::vector<size_t>& job_indicies, const std::vector<Job>& jobs, const Stage& bottleneck, const size_t bottleneck_index, const float safety_factor, const size_t stage_count) 
	{
		std::vector<time_t> brd(jobs.size(), 0);
		
		// preload
		for (const size_t j : job_indicies) {
			brd[j] = jobs[j].due_date;
		}

		// compute
		for (const size_t j : job_indicies) {
			for (size_t i = stage_count - 1; i != static_cast<size_t>(bottleneck_index - 1); i--) {
				brd[j] -= (jobs[j][i].processing_time() / bottleneck.avg_throughput()) * safety_factor;
			}
		}

		return brd;
	}


	float bpss_atcs_index(const Job& job, const size_t stage_index, const time_t setup_time, const time_t current_time, const time_t bottleneck_due_date, const float avg_p, const float avg_s, const float K1, const float K2)
	{
		const double wspt = job.weight / job[stage_index].processing_time();
		const double tardiness_cost = static_cast<double>(std::max(bottleneck_due_date - job[stage_index].processing_time() - current_time, static_cast<time_t>(0))) / static_cast<double>(K1 * avg_p);
		const double setup_cost = static_cast<double>(setup_time) / static_cast<double>(K2 * avg_s);

		return wspt * std::exp(-1.0 * tardiness_cost) * exp(-1.0 * setup_cost);
	}

	
	Schedule FlexibleFlowShop::bpss(const float safety_factor)
	{
		const ProductionLine& prod_line = *m_prod_line;

		// these represent the indicies of the jobs vector
		std::vector<size_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<size_t>(0), m_jobs.size()));

		// sort jobs by release dates;
		std::ranges::stable_sort(job_indicies, [this](const size_t left, const size_t right) -> bool {
			return m_jobs.at(left).release_date < m_jobs.at(right).release_date;
		});

		// STEP I: bottleneck identification
		const size_t bottleneck_index = determine_bottleneck(m_jobs, prod_line);

		SL_INFO("bottleneck='{}'", m_prod_line->at(bottleneck_index).name);		

		// STEP II: bottleneck release/due calculation
		std::vector<time_t> bottleneck_release(job_indicies.size(), 0);
		std::vector<time_t> bottleneck_due(job_indicies.size(), 0);

		for (const size_t j : job_indicies) {
			bottleneck_release[j] = m_jobs[j].release_date;
			bottleneck_due[j] = m_jobs[j].due_date;
		}

		for (const size_t j : job_indicies) {
			for (size_t i = 0; i < bottleneck_index; i++) {
				bottleneck_release[j] += (m_jobs[j][i].processing_time() / m_prod_line->at(i).avg_throughput()) * safety_factor;
			}
		}

		for (const size_t j : job_indicies) {
			for (size_t i = stage_count() - 1; i > bottleneck_index && i != static_cast<size_t>(-1); i--) {
				bottleneck_due[j] -= (m_jobs[j][i].processing_time() / m_prod_line->at(i).avg_throughput()) * safety_factor;
			}
		}
		

		for (const size_t i : job_indicies) {
			std::println("br: job='{}', r={}", m_jobs[i].name, bottleneck_release[i]);
		}


		for (const size_t i : job_indicies) {
			std::println("bd: job='{}', r={}", m_jobs[i].name, bottleneck_due[i]);
		}

		// STEP III: determine machine priority
		// TODO: implement - look into machine_cmp (below)

		// STEP IV: ATCS schedule
		const Stage& bottleneck_stage = m_prod_line->at(bottleneck_index);
		const std::vector<Machine>& machines = bottleneck_stage.machines();
		const auto machine_cmp = [&machines](const size_t li, const size_t ri) -> bool {
			return machines[li].speed < machines[ri].speed;
		};
		std::priority_queue<size_t, std::vector<size_t>, decltype(machine_cmp)> available_machines(machine_cmp); // prefer faster machines
		
		for (size_t i = 0; i < machines.size(); i++) {
			available_machines.push(i);
		}

		SL_INFO("queue size={}", available_machines.size());

		time_t avg_processing_time = 0.f;
		time_t avg_setup_time = 0.f;
		for (const Job& job : m_jobs) {
			avg_processing_time += job[bottleneck_index].processing_time();
			avg_setup_time += job[bottleneck_index].setup_time(); 
		}

		avg_processing_time /= static_cast<time_t>(m_jobs.size());
		// technically we should also account for the # of jobs in the family
		// but that's way to expensive and the results are probably negligible
		avg_setup_time /= static_cast<time_t>(m_jobs.size()); 

		std::vector<float> atcs_values(job_indicies.size(), 0.f); // index relative to job
		for (size_t i = 0; i < job_indicies.size(); i++) {
			// already scheduled jobs will be placed at the front of the job_indicies vector
			// that's why we only update jobs i..n-1
			for (size_t j = i; j < job_indicies.size(); j++) {
				// atcs_values[i] = bpss_atcs_index(m_jobs[i], bottleneck_index, )
			}
		}

		return Schedule{m_prod_line, m_jobs, job_indicies};
	}
	
} // namespace sl
