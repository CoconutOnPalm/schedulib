#pragma once

#include <vector>
#include <unordered_map>
#include <ostream>
#include <memory>
#include <expected>

#include <toml++/toml.hpp>
 
#include "../global.hpp"
#include "../util/not-null.hpp"
#include "../util/error.hpp"
#include "../job/job.hpp"


namespace sl::_internal
{

	class ScheduleGraph
	{
	public:

		struct JobData 
		{
			time_t p {}; // processing time (accounted for machine speed)
			time_t setup {}; // setup time (accounted for after gap)
			time_t setup_start { 0 };
			time_t start { 0 };
			time_t finish { 0 };
		};

		struct CriticalPath
		{
			// pre-start/finish taken from JobData
			time_t post_start {};
			time_t post_finish {};
			time_t slack {};
			bool is_critical { false };
		};

		struct SGNode
		{
			index_t job_index {};
			index_t predecessor { _internal::null_index };
			time_t makespan { 0 }; // total time on this node
			index_t machine_index { _internal::null_index };
			JobData data;
			CriticalPath critical_path;
		};

	private:

		std::vector<std::unordered_map<index_t, SGNode>> m_graph;
		const std::vector<Job>& m_jobs; // guaranteed not to change, lifetime OK
		mutable bool m_cp_cached { false }; // critical path cached? 

	public:

		ScheduleGraph(const size_t stage_count, const std::vector<Job>& jobs);
		~ScheduleGraph() = default;

		auto add_task(const index_t stage_index, const index_t job_index, const index_t predecessor_job_index, const index_t machine_index, const time_t p) -> std::expected<time_t, Error>;

		auto makespan_at(const index_t stage_index, const index_t job_index) const -> std::expected<time_t, Error>;
		auto tardiness_at(const index_t job_index) const -> std::expected<time_t, Error>;

		auto dump(const ::sl::nnull_shared_ptr<const ProductionLine>& prod_line) const -> std::expected<toml::table, Error>;

	private:

		void update_critical_path();

	};

} // namespace sl::_internal
