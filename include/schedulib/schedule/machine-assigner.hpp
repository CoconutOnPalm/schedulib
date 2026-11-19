#pragma once

#include <vector>
#include <unordered_map>
#include <expected>

#include "../util/error.hpp"
#include "machine-internal-schedule.hpp"
#include "../job/job.hpp"

namespace sl::_internal
{
	
	class MachineAssigner
	{
	private:

		struct Range 
		{ 
			double a{0}; double b{0};
			bool contains(const double x) const { return x >= a && x <= b; } 
		};

		const std::span<const Job* const> m_jobs;
		const index_t m_stage_index;

		std::unordered_map<index_t, Range> m_machine_speeds; // maps machine index to its speed
		std::unordered_map<index_t, Range> m_job_proc_times; // maps job index to its speed

		std::vector<index_t> m_machine_order; // machine indicies ordered increasingly by speed
		std::vector<index_t> m_job_order; // job indicies ordered increasingly by processing time (not normalized)
		mutable size_t m_remaining;

	public:

		MachineAssigner(const index_t stage_index, const std::span<const Machine> machines, const std::span<const Job* const> jobs);
		~MachineAssigner() = default;

		index_t assign(const double current_time, const index_t job_index, const std::span<const MachineInternalSchedule> machine_availability) const;
		index_t find_best_candidate(const double current_time, const index_t job_index, const std::span<const MachineInternalSchedule> machine_availability) const;

	private:

		double distance(const index_t job_index, const index_t machine_index) const;

	};
	
} // namespace sl::_internal
