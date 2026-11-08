#include <schedulib/schedule/machine-assigner.hpp>

#include <ranges>
#include <algorithm>



namespace sl::_internal
{

	MachineAssigner::MachineAssigner(const index_t stage_index, const std::span<const Machine> machines, const std::span<const Job* const> jobs)
		: m_jobs{jobs}
		, m_stage_index{stage_index}
		, m_machine_order(std::ranges::to<std::vector>(std::views::iota(static_cast<size_t>(0), machines.size())))
		, m_job_order(std::ranges::to<std::vector>(std::views::iota(static_cast<size_t>(0), jobs.size())))
		, m_remaining{jobs.size()}
	{
		if (machines.empty() || jobs.empty()) {
			return;
		}
		for (const Job* const j : jobs) {
			SL_ASSERT(stage_index < j->available_stages());
		}

		std::ranges::stable_sort(m_machine_order, [&machines](const index_t left, const index_t right) -> bool {
			return machines[left].speed() < machines[right].speed();
		});
		std::ranges::stable_sort(m_job_order, [&jobs, stage_index](const index_t left, const index_t right) -> bool {
			return jobs[left]->task_at(stage_index).processing_time() < jobs[right]->task_at(stage_index).processing_time();
		});

		double total_machine_speed = 0;
		for (const Machine& m : machines) {
			total_machine_speed += m.speed();
		}
		double total_processing_time = 0;
		for (const Job* const j : jobs) {
			total_processing_time += j->task_at(stage_index).processing_time();
		}

		SL_ASSERT(total_machine_speed != 0.0);
		SL_ASSERT(total_processing_time != 0.0);

		double mlowb = 0; // machine lower bound
		for (const index_t m : m_machine_order) {
			const double a = mlowb;
			const double b = mlowb + machines[m].speed() / total_machine_speed;
			m_machine_speeds[m] = { a, b };
			mlowb = b;
		}

		double jlowb = 0; // job lower bound
		for (const index_t m : m_job_order) {
			const double a = jlowb;
			const double b = jlowb + jobs[m]->task_at(stage_index).processing_time() / total_processing_time;
			m_job_proc_times[m] = { a, b };
			jlowb = b;
		}
	}


	index_t MachineAssigner::assign(const double current_time, const index_t job_index, const std::span<const MachineInternalSchedule> machine_availability) const
	{
		SL_ASSERT(job_index < m_job_order.size());
		SL_ASSERT(m_job_proc_times.contains(job_index));
		SL_ASSERT(m_remaining > 0);

		double best_rank = std::numeric_limits<double>::max();
		index_t best_machine = _internal::null_index;

		// if (m_remaining == 1) {
		// 	// schedule on a machine that gives the best makespan
		// 	for (const auto& [index, _] : m_machine_speeds) {
		// 		const MachineInternalSchedule& machine = machine_availability[index];
		// 		const index_t prev = machine.last_scheduled();
		// 		const double p = m_jobs[job_index]->task_at(m_stage_index).processing_time();
		// 		const double s = prev == null_index 
		// 			? Job::setup_time(*m_jobs[job_index], m_stage_index)
		// 			: Job::setup_time(*m_jobs[prev], *m_jobs[job_index], m_stage_index);
		// 		const double completion_estimate = machine.current_time() + s + p / machine.speed();

		// 		if (completion_estimate < best_rank) {
		// 			best_rank = completion_estimate;
		// 			best_machine = index;
		// 		}
		// 	}

		// 	SL_ASSERT(best_machine != null_index);
		// 	m_remaining--;
		// 	return best_machine;
		// }

		// compute machine rank
		for (const auto& [index, mrange] : m_machine_speeds) {
			const MachineInternalSchedule& machine = machine_availability[index];
			const index_t prev = machine.last_scheduled();
			const double p = m_jobs[job_index]->task_at(m_stage_index).processing_time();
			const double s = prev == null_index 
				? Job::setup_time(*m_jobs[job_index], m_stage_index)
				: Job::setup_time(*m_jobs[prev], *m_jobs[job_index], m_stage_index);
			const double completion_estimate = machine.current_time() + s + p / machine.speed();

			// const double d = distance(job_index, index);
			// const double available_in = machine_availability[index].current_time() - current_time;
			// softplus
			// const double rank = -d * std::log(1.0 + std::exp(static_cast<double>(available_in)));
			// ReLU
			// const double rank = d * std::max(1.0 + available_in, 1.0);
			const double rank = completion_estimate;

			// the lower rank the better
			if (rank < best_rank) {
				best_rank = rank;
				best_machine = index;
			}
		}

		if (best_machine == _internal::null_index) {
			SL_INTERNAL_ERROR("MachineAssigner: no available machines");
		}
		
		m_remaining--;
		return best_machine;
	}


	double MachineAssigner::distance(const index_t job_index, const index_t machine_index) const
	{
		SL_ASSERT(m_job_proc_times.contains(job_index));
		SL_ASSERT(m_machine_speeds.contains(machine_index));

		const Range& jrange = m_job_proc_times.at(job_index);
		const Range& mrange = m_machine_speeds.at(machine_index);

		// middle points
		const double j = (jrange.a + jrange.b) / 2.0;
		const double m = (mrange.a + mrange.b) / 2.0;

		return std::abs(m - j);
	}



} // namespace sl::_internal
