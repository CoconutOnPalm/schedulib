#pragma once

#include <unordered_map>
#include <memory>

#include "../util/not-null.hpp"
#include "../production-line/production-line.hpp"
#include "../job/job.hpp"
#include "schedule-graph.hpp"


namespace sl
{
	enum class FileType {
		YAML,
		TOML,
		JSON,

		_COUNT // keep last
	};

	class Schedule
	{
	private:

		const nnull_shared_ptr<const ProductionLine> m_prod_line;
		const nnull_shared_ptr<const std::vector<Job>> m_jobs;

		std::vector<index_t> m_schedule; // indicies of m_jobs
		_internal::ScheduleGraph m_schedule_graph;

		// cache important data
		mutable time_t m_tardiness {};
		mutable time_t m_makespan {};

	public:

		Schedule(const Schedule&) = default;
		~Schedule() = default;

		time_t tardiness() const;
		time_t makespan() const;

		std::vector<Job> order() const;

		void dump_to_file(const std::string_view path) const;
		void dump_to_stream(std::ostream& ostream, const FileType file_type) const;

		void local_search(const size_t max_iterations);

	protected:

		Schedule(const nnull_shared_ptr<const ProductionLine>& prod_line, const nnull_shared_ptr<const std::vector<Job>> jobs, const std::span<const index_t> job_order);

	private:

		void update_tardiness();
		void update_makespan();
		void construct_graph();
		_internal::ScheduleGraph reconstruct_graph(const _internal::ScheduleGraph& base_graph, const index_t start_stage, const std::span<const index_t> order);

		void dump_to_file_impl(const _internal::ScheduleGraph& graph, const std::string_view path) const;
		void dump_to_stream_impl(const _internal::ScheduleGraph& graph, std::ostream& ostream, const FileType file_type) const;

		friend class FlexibleFlowShop;

	};
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::FileType, char_T> : std::formatter<std::string>
{
	auto format(const sl::FileType& file_type, std::format_context& ctx) const
	{
		std::string str;
		switch (file_type)
		{
		case sl::FileType::YAML:
			str = "yaml";
			break;
		case sl::FileType::TOML:
			str = "toml";
			break;
		case sl::FileType::JSON:
			str = "json";
			break;
		default:
			str = "FileType::undefined";
			break;
		}
		return std::formatter<std::string>::format(std::format("{}", str), ctx);
	}
};