#pragma once

#include <unordered_map>
#include <memory>
#include <filesystem>

#include "../util/not-null.hpp"
#include "../production-line/production-line.hpp"
#include "../job/job.hpp"
#include "../serialize/file-type.hpp"
#include "schedule-graph.hpp"


namespace sl
{
	struct ImprovementDiagnostics {
		bool ok; // determines if the algorithm actually ran
		size_t improvement_count; // number of improvements
		size_t iterations; // number of iterations the algorithm took

		inline bool improved() const { return improvement_count > 0; }
	};

	class Schedule
	{
	private:

		const nnull_shared_ptr<const ProductionLine> m_prod_line;
		const nnull_shared_ptr<const std::vector<Job>> m_jobs;

		std::vector<index_t> m_schedule; // indicies of m_jobs
		std::unique_ptr<_internal::ScheduleGraph> m_schedule_graph; // guaranteed not null

		// cache important data
		mutable time_t m_tardiness {};
		mutable time_t m_makespan {};

	public:

		Schedule(const Schedule& other);
		virtual ~Schedule() = default;

		time_t tardiness() const;
		time_t makespan() const;

		std::vector<Job> order() const;

		void dump_to_file(const std::filesystem::path& path) const;
		void dump_to_stream(std::ostream& ostream, const FileType file_type) const;

		ImprovementDiagnostics local_search(const Neighborhood neighborhood, const size_t max_iterations, const size_t stagnation_tolerance, size_t depth = 0, const double tardiness_weight = 0.5, const double makespan_weight = 0.5);
		ImprovementDiagnostics tabu_search(const Neighborhood neighborhood, const size_t max_iterations, const size_t stagnation_tolerance, const size_t tabu_size, size_t depth = 0, const double tardiness_weight = 0.5, const double makespan_weight = 0.5);
		ImprovementDiagnostics simulated_annealing(const Neighborhood neighborhood, const size_t max_iterations, const size_t stagnation_tolerance, const double initial_temperature, const double cooling_coefficient, size_t depth = 0, const uint64_t rng_seed = 0, const double tardiness_weight = 0.5, const double makespan_weight = 0.5);

		// 'private'
		_internal::ScheduleGraph& __schedule_graph() { SL_ASSERT(m_schedule_graph); return *m_schedule_graph; }

	protected:

		Schedule(const nnull_shared_ptr<const ProductionLine>& prod_line, const nnull_shared_ptr<const std::vector<Job>> jobs, const std::span<const index_t> job_order);

		void update_tardiness();
		void update_makespan();
		void construct_graph();
		_internal::ScheduleGraph reconstruct_graph(const _internal::ScheduleGraph& base_graph, const index_t start_stage, std::vector<index_t>&& order);

		void replace_graph(std::unique_ptr<_internal::ScheduleGraph>&& new_graph);

		void dump_to_file_impl(const _internal::ScheduleGraph& graph, const std::filesystem::path& path) const;
		void dump_to_stream_impl(const _internal::ScheduleGraph& graph, std::ostream& ostream, const FileType file_type) const;

		friend class FlexibleFlowShop;

	};
	
} // namespace sl