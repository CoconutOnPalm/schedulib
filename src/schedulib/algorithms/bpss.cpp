#include <schedulib/flexible-flow-shop.hpp>

#include <algorithm>
#include <ranges>
#include <cmath>
#include <queue>

#include <schedulib/util/macros.hpp>


namespace sl
{
	constexpr static index_t _null_index = static_cast<index_t>(-1);

	struct InternalMachineSchedule
	{
		index_t last_scheduled_job_index {_null_index};
		time_t current_time {};
	};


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

			const time_t total_processing_time = processing_time / stage.throughput();

			if (total_processing_time >= max_p) {
				max_p = total_processing_time;
				max_p_stage = i;
			}
		}

		return max_p_stage;
	}

	std::vector<time_t> bottleneck_release_dates(const std::vector<index_t>& job_indicies, const std::vector<Job>& jobs, const Stage& bottleneck, const index_t bottleneck_index, const float safety_factor)
	{
		std::vector<time_t> brd(jobs.size(), 0);

		// preload
		for (const index_t j : job_indicies) {
			brd[j] = jobs[j].release_date;
		}

		// compute
		for (const index_t j : job_indicies) {
			for (size_t i = 0; i < bottleneck_index; i++) {
				brd[j] += (jobs[j][i].processing_time() / bottleneck.avg_throughput()) * safety_factor;
			}
		}

		return brd;
	}

	std::vector<time_t> bottleneck_due_dates(const std::vector<index_t>& job_indicies, const std::vector<Job>& jobs, const Stage& bottleneck, const index_t bottleneck_index, const float safety_factor, const size_t stage_count)
	{
		std::vector<time_t> brd(jobs.size(), 0);

		// preload
		for (const index_t j : job_indicies) {
			brd[j] = jobs[j].due_date;
		}

		// compute
		for (const size_t j : job_indicies) {
			for (index_t i = stage_count - 1; i != static_cast<index_t>(bottleneck_index - 1); i--) {
				brd[j] -= (jobs[j][i].processing_time() / bottleneck.avg_throughput()) * safety_factor;
			}
		}

		return brd;
	}


	float bpss_atcs_index(const Job& job, const index_t stage_index, const time_t setup_time, const time_t current_time, const time_t bottleneck_due_date, const float avg_p, const float avg_s, const float K1, const float K2)
	{
		constexpr static float eps = std::numeric_limits<float>::epsilon();
		const double wspt = job.weight / job[stage_index].processing_time();
		const double tardiness_cost = (FLOAT_EQ(K1, 0) || FLOAT_EQ(avg_p, 0)) ? 0 : static_cast<double>(std::max(bottleneck_due_date - job[stage_index].processing_time() - current_time, static_cast<time_t>(0))) / static_cast<double>(K1 * avg_p);
		const double setup_cost = (FLOAT_EQ(K2, 0) || FLOAT_EQ(avg_s, 0)) ? 0 : static_cast<double>(setup_time) / static_cast<double>(K2 * avg_s);

		return wspt * std::exp(-1.0 * tardiness_cost) * exp(-1.0 * setup_cost);
	}


	Schedule FlexibleFlowShop::bpss(const float safety_factor, const float K1, const float K2) const
	{
		const ProductionLine& prod_line = *m_prod_line;

		// these represent the indicies of the jobs vector
		std::vector<index_t> job_indicies = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), m_jobs.size()));

		// sort jobs by release dates;
		std::ranges::stable_sort(job_indicies, [this](const size_t left, const size_t right) -> bool {
			return m_jobs.at(left).release_date < m_jobs.at(right).release_date;
			});

		// STEP I: bottleneck identification
		const index_t bottleneck_index = determine_bottleneck(m_jobs, prod_line);

		SL_INFO("bottleneck='{}'", m_prod_line->at(bottleneck_index).name);

		// STEP II: bottleneck release/due calculation
		std::vector<time_t> bottleneck_release(job_indicies.size(), 0);
		std::vector<time_t> bottleneck_due(job_indicies.size(), 0);

		for (const index_t j : job_indicies) {
			bottleneck_release[j] = m_jobs[j].release_date;
			bottleneck_due[j] = m_jobs[j].due_date;
		}

		for (const index_t j : job_indicies) {
			for (size_t i = 0; i < bottleneck_index; i++) {
				bottleneck_release[j] += (m_jobs[j][i].processing_time() / m_prod_line->at(i).avg_throughput()) * safety_factor;
			}
		}

		for (const index_t j : job_indicies) {
			for (size_t i = stage_count() - 1; i > bottleneck_index && i != static_cast<size_t>(-1); i--) {
				bottleneck_due[j] -= (m_jobs[j][i].processing_time() / m_prod_line->at(i).avg_throughput()) * safety_factor;
			}
		}


		for (const index_t i : job_indicies) {
			std::println("br: job='{}', r={}", m_jobs[i].name, bottleneck_release[i]);
		}


		for (const index_t i : job_indicies) {
			std::println("bd: job='{}', r={}", m_jobs[i].name, bottleneck_due[i]);
		}

		// STEP III: determine machine priority
		// TODO: implement - look into machine_cmp (below)

		// STEP IV: ATCS schedule
		const Stage& bottleneck_stage = m_prod_line->at(bottleneck_index);
		const std::vector<Machine>& machines = bottleneck_stage.machines();

		// std::priority_queue<index_t, std::vector<index_t>, decltype(machine_cmp)> available_machines(machine_cmp); // prefer faster machines
		std::vector<index_t> available_machines = std::ranges::to<std::vector>(std::views::iota(static_cast<index_t>(0), machines.size()));

		// for (size_t i = 0; i < machines.size(); i++) {
		// 	available_machines.push(i);
		// }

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

		// for each machine keep track of the assigned jobs (indicies)
		std::vector<InternalMachineSchedule> machine_schedule(bottleneck_stage.machine_count());
		std::vector<float> atcs_values(job_indicies.size(), 0.f); // index relative to job

		const auto machine_cmp = [&machine_schedule, &machines](const size_t li, const size_t ri) -> bool {
			return machine_schedule[li].current_time < machine_schedule[ri].current_time || machines[li].speed < machines[ri].speed;
		};

		for (size_t i = 0; i < job_indicies.size(); i++) {
			// already scheduled jobs will be placed at the front of the job_indicies vector
			// that's why we only update jobs i..n-1

			// we will be scheduling the next job on this machine
			const index_t machine_index = available_machines.front();

			for (size_t j = i; j < job_indicies.size(); j++) {
				const Job& job = m_jobs[job_indicies[j]];

				const time_t s =
					(machine_schedule[machine_index].last_scheduled_job_index == _null_index)
					? job[bottleneck_index].setup_time()
					: setup_time(m_jobs[job_indicies[machine_schedule[machine_index].last_scheduled_job_index]], job, bottleneck_index);

				const time_t time = std::max(bottleneck_release[job_indicies[j]], machine_schedule[machine_index].current_time);

				atcs_values[j] = bpss_atcs_index(job, bottleneck_index, s, time, bottleneck_due[job_indicies[j]], avg_processing_time, avg_setup_time, K1, K2);
			}

			std::stable_sort(job_indicies.begin() + i, job_indicies.end(), [&atcs_values](const index_t left, const index_t right) -> bool {
				return atcs_values[left] > atcs_values[right];
			});

			const index_t selected_job_index = job_indicies[i];
			const time_t p = m_jobs[selected_job_index].task(bottleneck_index).processing_time() / machines[machine_index].speed;
			machine_schedule[machine_index].last_scheduled_job_index = selected_job_index;
			machine_schedule[machine_index].current_time = std::max(bottleneck_release[selected_job_index], machine_schedule[machine_index].current_time) + p;

			// TODO: we changed only one element - replace with insertion sort
			std::ranges::stable_sort(available_machines, machine_cmp);

			std::println("iteration {} jobs:", i);
			for (const index_t j : job_indicies) { std::print("{}, ", m_jobs[j].name); }
			std::println();
			std::println("iteration {} atcs:", i);
			for (size_t i = 0; i < atcs_values.size(); i++) { std::print("{}, ", atcs_values[i]); }
			std::println();
		}

		return Schedule{ m_prod_line, m_jobs, job_indicies };
	}

} // namespace sl
