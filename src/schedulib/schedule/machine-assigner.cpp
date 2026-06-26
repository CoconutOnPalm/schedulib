#include <schedulib/schedule/machine-assigner.hpp>

#include <ranges>
#include <algorithm>



namespace sl::_internal
{

	MachineAssigner::MachineAssigner(const index_t stage_index, const std::span<const Machine> machines, const std::span<const Job> jobs)
		: m_machine_order(std::ranges::to<std::vector>(std::views::iota(static_cast<size_t>(0), machines.size())))
		, m_job_order(std::ranges::to<std::vector>(std::views::iota(static_cast<size_t>(0), jobs.size())))
	{
		if (machines.empty() || jobs.empty()) {
			return;
		}
		for (const Job& j : jobs) {
			SL_ASSERT(stage_index < j.available_stages());
		}

		std::ranges::stable_sort(m_machine_order, [&machines](const index_t left, const index_t right) -> bool {
			return machines[left].speed() < machines[right].speed();
			});
		std::ranges::stable_sort(m_job_order, [&jobs, stage_index](const index_t left, const index_t right) -> bool {
			return jobs[left].task(stage_index).processing_time() < jobs[right].task(stage_index).processing_time();
			});

		float total_machine_speed = 0;
		for (const Machine& m : machines) {
			total_machine_speed += m.speed();
		}
		float total_processing_time = 0;
		for (const Job& j : jobs) {
			total_processing_time += j.task(stage_index).processing_time();
		}

		float mlowb = 0; // machine lower bound
		for (const index_t m : m_machine_order) {
			const float a = mlowb;
			const float b = mlowb + machines[m].speed() / total_machine_speed;
			m_machine_speeds[m] = { a, b };
			mlowb = b;
		}

		float jlowb = 0; // job lower bound
		for (const index_t m : m_job_order) {
			const float a = jlowb;
			const float b = jlowb + jobs[m].task(stage_index).processing_time() / total_processing_time;
			m_job_proc_times[m] = { a, b };
			jlowb = b;
		}

		SL_INFO("Machines: {}", m_machine_order);
		for (const auto& [index, range] : m_machine_speeds) {
			std::println("\t[{}]: [{}, {})", index, range.a, range.b);
		}
		SL_INFO("Jobs: {}", m_job_order);
		for (const auto& [index, range] : m_job_proc_times) {
			std::println("\t[{}]: [{}, {})", index, range.a, range.b);
		}
	}


	index_t MachineAssigner::assign(const float current_time, const index_t job_index, const std::span<const MachineInternalSchedule> machine_availability) const
	{
		SL_ASSERT(job_index < m_job_order.size());
		SL_ASSERT(m_job_proc_times.contains(job_index));

		float best_rank = std::numeric_limits<float>::max();
		index_t best_machine = _internal::null_index;

		// compute machine rank
		for (const auto& [index, mrange] : m_machine_speeds) {
			const float d = distance(job_index, index);
			const float available_in = machine_availability[index].current_time() - current_time;
			// softplus
			// const float rank = -d * std::log(1.0 + std::exp(static_cast<double>(available_in)));
			// ReLU
			const float rank = d * std::max(1.f + available_in, 1.f);
			SL_INFO("(j={}) [{}]: rank={}, d={}, a={}, tm={}, tc={}", job_index, index, rank, d, available_in, machine_availability[index].current_time(), current_time);

			// the lower rank the better
			if (rank < best_rank) {
				best_rank = rank;
				best_machine = index;
			}
		}

		if (best_machine == _internal::null_index) {
			SL_ERROR("MachineAssigner: no available machines");
		}

		SL_INFO("selected={}", best_machine);

		return best_machine;
	}


	float MachineAssigner::distance(const index_t job_index, const index_t machine_index) const
	{
		SL_ASSERT(m_job_proc_times.contains(job_index));
		SL_ASSERT(m_machine_speeds.contains(machine_index));

		const Range& jrange = m_job_proc_times.at(job_index);
		const Range& mrange = m_machine_speeds.at(machine_index);

		// middle points
		const float j = (jrange.a + jrange.b) / 2.f;
		const float m = (mrange.a + mrange.b) / 2.f;

		return std::abs(m - j);
	}



} // namespace sl::_internal
