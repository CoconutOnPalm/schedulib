#pragma once

#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <ostream>
#include <memory>
#include <expected>

#include <toml++/toml.hpp>

#include "../util/not-null.hpp"
#include "../util/error.hpp"
#include "schedule-graph-node.hpp"


namespace sl 
{
	enum class Neighborhood : uint8_t
	{
		Complete 	= 0,
		Adjacent 	= 1,
		CT 			= 2, // critical transpose
		N5 			= 3, // critical end transpose
		CET 		= 3, // critical end transpose
		ECET 		= 4, // extended CET
		CE3P 		= 5, // critical end 3-permutation
		ICT			= 6, // iterative critical transpose
		HybridN5	= 7, // iterative critical transpose

		_Count,
	};
}


namespace sl::_internal
{
	struct CriticalBlock
	{
		index_t stage;
		std::vector<index_t> jobs;

		friend auto operator<=>(const CriticalBlock& left, const CriticalBlock& right) {
			return left.stage != right.stage
				? left.stage <=> right.stage
				: left.jobs <=> right.jobs;
		}
		friend bool operator==(const CriticalBlock& left, const CriticalBlock& right) {
			return left.stage == right.stage && left.jobs == right.jobs;
		}
	};

	struct NeighborhoodMove {
		struct Swap {
			index_t i{}, j{};
			friend auto operator<=>(const Swap&, const Swap&) = default;
			friend bool operator==(const Swap&, const Swap&) = default;
		};
		std::vector<Swap> swaps;

		friend auto operator<=>(const NeighborhoodMove&, const NeighborhoodMove&) = default;
		friend bool operator==(const NeighborhoodMove&, const NeighborhoodMove&) = default;
	};

	class ScheduleGraph
	{
	private:

		const size_t m_stage_count;
		std::vector<std::unordered_map<index_t, SGNode>> m_graph; // need const-time access
		const std::vector<Job>& m_jobs; // guaranteed not to change, lifetime OK
		std::vector<std::vector<index_t>> m_order; // topological order in each stage
		mutable bool m_critical_path_cached { false }; // critical path cached? 
		bool m_caching_enabled { true };

		std::unordered_map<index_t, std::vector<CriticalBlock>> m_critical_blocks;

		SGNode null_node;

	public:

		ScheduleGraph(const size_t stage_count, const std::vector<Job>& jobs, const std::span<const index_t> order);
		ScheduleGraph(const ScheduleGraph&) = default;
		ScheduleGraph(ScheduleGraph&&) = default;
		~ScheduleGraph() = default;

		auto add_task(const index_t stage_index, const index_t job_index, const index_t predecessor_job_index, const index_t machine_index, const time_t p) -> std::expected<time_t, Error>;
		void clear_stages(const index_t first_cleared_stage, const std::span<const index_t> order);
		void update();

		auto makespan_at(const index_t stage_index, const index_t job_index) const -> std::expected<time_t, Error>;
		double makespan() const;
		auto tardiness_at(const index_t job_index) const -> std::expected<time_t, Error>;
		double tardiness() const;

		const std::vector<index_t>& partial_order(const index_t stage) const;
		const std::vector<std::vector<index_t>>& graph_order() const { return m_order; }

		std::vector<NeighborhoodMove> moves(const index_t stage, const Neighborhood neighborhood) const;

		auto dump(const ::sl::nnull_shared_ptr<const ProductionLine>& prod_line) const -> std::expected<toml::table, Error>;

		void enable_caching(const bool flag) { m_caching_enabled = flag; }

	private:

		std::vector<NeighborhoodMove> ct_moves(const index_t stage) const;
		std::vector<NeighborhoodMove> n5_moves(const index_t stage) const;
		std::vector<NeighborhoodMove> ecet_moves(const index_t stage) const;
		std::vector<NeighborhoodMove> ce3p_moves(const index_t stage) const;
		std::vector<NeighborhoodMove> ict_moves(const index_t stage) const;
		std::vector<NeighborhoodMove> adjacent_moves(const index_t = {}) const;
		std::vector<NeighborhoodMove> all_moves(const index_t = {}) const;
		std::vector<NeighborhoodMove> hybrid_n5_moves(const index_t stage) const;

		const SGNode& from_position(const SGNode::Position& position) const;
		inline const SGNode& left(const SGNode& node) const  { return from_position(node.left());  }
		inline const SGNode& right(const SGNode& node) const { return from_position(node.right()); }
		inline const SGNode& up(const SGNode& node) const    { return from_position(node.up());    }
		inline const SGNode& down(const SGNode& node) const  { return from_position(node.down());  }

		SGNode& from_position(const SGNode::Position& position);
		inline SGNode& left(const SGNode& node)  { return from_position(node.left());  }
		inline SGNode& right(const SGNode& node) { return from_position(node.right()); }
		inline SGNode& up(const SGNode& node)    { return from_position(node.up());    }
		inline SGNode& down(const SGNode& node)  { return from_position(node.down());  }

		bool is_position_valid(const SGNode::Position& position) const;
		using CriticalPath = std::vector<std::vector<bool>>; // <job idx, "is actuall on path?">
		bool dfs_critical_path(CriticalPath& path, const SGNode& start) const;
		void update_critical_path();
	};

} // namespace sl::_internal


template <typename char_T>
struct std::formatter<sl::Neighborhood, char_T> : std::formatter<std::string>
{
	auto format(const sl::Neighborhood& neighborhood, std::format_context& ctx) const
	{
		std::string str;
		switch (neighborhood) {
		case sl::Neighborhood::Adjacent: str = "Adjacent"; break;
		case sl::Neighborhood::Complete: str = "Complete"; break;
		case sl::Neighborhood::CT: str = "CT"; break;
		case sl::Neighborhood::N5: str = "N5"; break;
		case sl::Neighborhood::ECET: str = "ECET"; break;
		case sl::Neighborhood::CE3P: str = "CE3P"; break;
		case sl::Neighborhood::ICT: str = "ICT"; break;
		case sl::Neighborhood::HybridN5: str = "Hybrid N5"; break;
		case sl::Neighborhood::_Count: SL_UNREACHABLE;
		}
		return std::formatter<std::string>::format(str, ctx);
	}
};
