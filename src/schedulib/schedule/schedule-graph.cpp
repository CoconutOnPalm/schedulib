#include <schedulib/schedule/schedule-graph.hpp>

#include <expected>
#include <queue>
#include <functional>
#include <algorithm>
#include <unordered_set>

#include <schedulib/util/macros.hpp>
#include <schedulib/util/error.hpp>


namespace sl::_internal
{

	ScheduleGraph::ScheduleGraph(const size_t stage_count, const std::vector<Job>& jobs, const std::span<const index_t> order)
		: m_graph(stage_count, std::unordered_map<index_t, SGNode>{})
		, m_jobs(jobs)
		, m_order(stage_count, std::ranges::to<std::vector>(order))
		, null_node(null_index, null_index, null_index, SGNode::JobData(0, 0, 0, 0, 0, Job(0, "", 0, 0, 0)), SGNode::Position{})
	{}

	// @return task finish time
	auto ScheduleGraph::add_task(const index_t stage_index, const index_t job_index, const index_t predecessor_job_index, const index_t machine_index, const time_t p) -> std::expected<time_t, Error>
	{
		m_critical_path_cached = false;
		SL_SOFT_ASSERT(job_index != null_index, ErrorCode::NULL_INDEX, "job index is null");
		SL_SOFT_ASSERT(stage_index < m_graph.size(), ErrorCode::DOMAIN_ERROR, "stage [{}] out of bounds [0,{})", stage_index, m_graph.size());
		SL_SOFT_ASSERT(job_index < m_jobs.size(), ErrorCode::DOMAIN_ERROR, "job [{}] of out bounds [0,{})", job_index, m_jobs.size());

		auto& stage = m_graph[stage_index];

		SL_SOFT_ASSERT(predecessor_job_index == null_index || stage.contains(predecessor_job_index), 
			ErrorCode::DOMAIN_ERROR, 
			"job [{}] not present in Schedule Graph at stage [{}] (predecessor of [{}])", predecessor_job_index, stage_index, job_index
		);
		SL_SOFT_ASSERT(stage_index == 0 || m_graph[stage_index - 1].contains(job_index), 
			ErrorCode::DOMAIN_ERROR, 
			"job [{}] parent not present in Schedule Graph at stage '{}'", job_index, stage_index - 1
		);

		const Job& job = m_jobs[job_index];

		// release date
		const time_t r_up = (stage_index > 0) ? m_graph.at(stage_index - 1).at(job_index).makespan() : 0;
		const time_t r_pred = (predecessor_job_index != null_index) ? stage.at(predecessor_job_index).makespan() : 0;
		const time_t r = std::max(std::max(r_up, r_pred), job.release_date());

		// setup time
		time_t s =
			(predecessor_job_index != null_index)
			? Job::setup_time(m_jobs[predecessor_job_index], job, stage_index)
			: Job::setup_time(job, stage_index);

		const time_t gap =
			(predecessor_job_index != null_index)
			? r - (stage.at(predecessor_job_index).makespan())
			: 0; // TODO: start setup at t=0

		// purely for visual purposes
		// while generating data, set release earlier (to start early setup) 
		const time_t remaining_s = std::max(s - gap, static_cast<time_t>(0)); // we setup the next job while waiting

		const time_t finish = r + remaining_s + p;

		SGNode::JobData job_data(p, s, (r - (s - remaining_s)), r, finish, job);
		SGNode::Position pred_pos {
			.row = stage_index,
			.col = predecessor_job_index,
		};
		
		SGNode new_node(job_index, stage_index, machine_index, std::move(job_data), std::move(pred_pos));
		if (pred_pos != SGNode::null_pos) {
			m_graph.at(pred_pos.row).at(pred_pos.col).set_successor(new_node.position());
		}
		new_node.critical_path_forward(r, finish);
		stage.emplace(job_index, std::move(new_node));

		return finish;
	}


	void ScheduleGraph::clear_stages(const index_t first_cleared_stage, const std::span<const index_t> order)
	{
		if (first_cleared_stage >= m_graph.size()) {
			SL_INTERNAL_ERROR("Clearing stage [{}] out of bounds [0,{})", first_cleared_stage, m_graph.size());
			return;
		}

		for (index_t i = first_cleared_stage; i < m_graph.size(); i++) {
			m_graph[i].clear();
			m_order[i] = std::ranges::to<std::vector>(order);
		}
	}

	void ScheduleGraph::update()
	{
		update_critical_path();
	}


	std::expected<time_t, Error> ScheduleGraph::makespan_at(const index_t stage_index, const index_t job_index) const
	{
		SL_SOFT_ASSERT(stage_index < m_graph.size(), ErrorCode::DOMAIN_ERROR, "stage [{}] out of bounds [0,{})", stage_index, m_graph.size());
		SL_SOFT_ASSERT(job_index < m_jobs.size(), ErrorCode::DOMAIN_ERROR, "job [{}] of out bounds [0,{})", job_index, m_jobs.size());

		const auto node_itr = m_graph[stage_index].find(job_index);
		
		SL_SOFT_ASSERT(node_itr != m_graph[stage_index].end(), ErrorCode::DOMAIN_ERROR, "job [{}] not found at stage [{}]", job_index, stage_index);

		const SGNode& node = node_itr->second;
		return node.makespan();
	}

	double ScheduleGraph::makespan() const
	{
		if (m_graph.empty()) { return 0; }

		const size_t last_stage = m_graph.size() - 1;

		// last stage may contain multiple machines - search the entire stage
		time_t Cmax = std::numeric_limits<time_t>::min();
		for (index_t job_index : m_order[last_stage]) {
			Cmax = std::max(Cmax, makespan_at(last_stage, job_index).value_or(Cmax));
		}
		return Cmax;
	}

	std::expected<time_t, Error> ScheduleGraph::tardiness_at(const index_t job_index) const
	{
		SL_SOFT_ASSERT(!m_graph.empty(), ErrorCode::TARGET_EMPTY, "schedule graph is empty");
		SL_SOFT_ASSERT(job_index < m_jobs.size(), ErrorCode::DOMAIN_ERROR, "job [{}] of out bounds [0,{})", job_index, m_jobs.size());
	
		const size_t stage_index = m_graph.size() - 1;
		const auto node_itr = m_graph[stage_index].find(job_index);
		SL_SOFT_ASSERT(node_itr != m_graph[stage_index].end(), ErrorCode::DOMAIN_ERROR, "job '{}' not found at stage '{}'", job_index, stage_index);

		const SGNode& node = node_itr->second;
		return node.tardiness();
	}

	double ScheduleGraph::tardiness() const
	{
		if (m_graph.empty()) { return 0; }
		const size_t last_stage = m_graph.size() - 1;
		
		double sum = 0.0;
		for (index_t job_index : m_order[last_stage]) {
			sum += tardiness_at(job_index).value_or(0);
		}
		return sum;
	}


	const std::vector<index_t>& ScheduleGraph::partial_order(const index_t stage) const
	{
		SL_ASSERT(stage < m_order.size());
		return m_order[stage];
	}

    std::vector<NeighborhoodMove> ScheduleGraph::moves(const index_t stage, const Neighborhood neighborhood) const
    {
		switch (neighborhood) {
		case Neighborhood::Complete:
			return all_moves();
		case Neighborhood::Adjacent:
			return adjacent_moves();
		case Neighborhood::CT:
			return ct_moves(stage);
		case Neighborhood::N5: // aka CET
			return n5_moves(stage);
		case Neighborhood::ECET:
			return ecet_moves(stage);
		case Neighborhood::CE3P:
			return ce3p_moves(stage);
		case Neighborhood::ICT:
			return ict_moves(stage);
		case Neighborhood::HybridN5:
			return hybrid_n5_moves(stage);
		case Neighborhood::_Count:
			SL_UNREACHABLE;
		}
		return n5_moves(stage); // so the compiler shuts up
    }

    std::vector<NeighborhoodMove> ScheduleGraph::ct_moves(const index_t stage) const
    {
		SL_ASSERT(m_critical_blocks.contains(stage));
		
		std::vector<NeighborhoodMove> moves;
		const auto& blocks = m_critical_blocks.at(stage);
		for (const auto& [stage, jobs] : blocks) {
			if (jobs.size() < 2) { 
				continue; 
			}
			index_t begin{null_index}, end{null_index};
			for (size_t i = 0; i < m_order[stage].size(); i++) {
				if (jobs.front() == m_order[stage][i]) {
					begin = i;
				} else if (jobs.back() == m_order[stage][i]) {
					end = i;
					break;
				}
			}
			SL_ASSERT(begin != null_index);
			SL_ASSERT(end != null_index);

			std::vector<NeighborhoodMove::Swap> swaps;
			swaps.reserve(end - begin - 1);
			for (const index_t i : std::views::iota(begin, end)) {
				swaps.push_back({i, i + 1});
			}
			moves.push_back({std::move(swaps)});
		}

		uniquify(moves);
		return moves;
    }

	std::vector<NeighborhoodMove> ScheduleGraph::n5_moves(const index_t stage) const
	{
		SL_ASSERT(m_critical_blocks.contains(stage));
		
		std::vector<NeighborhoodMove> moves;
		const auto& blocks = m_critical_blocks.at(stage);
		for (const auto& [stage, jobs] : blocks) {
			if (jobs.size() < 2) { 
				continue; 
			}
			NeighborhoodMove::Swap left_swap { null_index, null_index };
			NeighborhoodMove::Swap right_swap { null_index, null_index };
			for (size_t i = 0; i < m_order[stage].size(); i++) {
				if (jobs.front() == m_order[stage][i]) {
					left_swap = { i, i + 1 };
				} else if (jobs.back() == m_order[stage][i]) {
					SL_ASSERT(i > 0);
					right_swap = { i, i - 1 };
					break;
				}
			}
			moves.push_back({{left_swap}});
			if (jobs.size() > 2) {
				moves.push_back({{right_swap}});
			}
		}

		uniquify(moves);
		return moves;
	}

	std::vector<NeighborhoodMove> ScheduleGraph::ecet_moves(const index_t stage) const
	{
		SL_ASSERT(m_critical_blocks.contains(stage));
		
		std::vector<NeighborhoodMove> moves;
		const auto& blocks = m_critical_blocks.at(stage);
		for (const auto& [stage, jobs] : blocks) {
			if (jobs.size() < 2) { 
				continue; 
			}
			NeighborhoodMove::Swap left_swap { null_index, null_index };
			NeighborhoodMove::Swap right_swap { null_index, null_index };
			for (size_t i = 0; i < m_order[stage].size(); i++) {
				if (jobs.front() == m_order[stage][i]) {
					left_swap = { i, i + 1 };
				} else if (jobs.back() == m_order[stage][i]) {
					SL_ASSERT(i > 0);
					right_swap = { i, i - 1 };
					break;
				}
			}
			if (jobs.size() > 2) {
				moves.push_back({{left_swap, right_swap}});
			} else {
				moves.push_back({{left_swap}});
			}
		}

		uniquify(moves);
		return moves;
	}

    std::vector<NeighborhoodMove> ScheduleGraph::ce3p_moves(const index_t stage) const
    {
		SL_ASSERT(m_critical_blocks.contains(stage));
		
		std::vector<NeighborhoodMove> moves;
		const auto& blocks = m_critical_blocks.at(stage);
		for (const auto& [stage, jobs] : blocks) {
			if (jobs.size() < 3) {
				continue; 
			}
			std::array<index_t, 3> front; front.fill(null_index);
			std::array<index_t, 3> back; back.fill(null_index);
			std::pair<size_t, size_t> left_swap { null_index, null_index };
			std::pair<size_t, size_t> right_swap { null_index, null_index };
			for (size_t i = 0; i < m_order[stage].size(); i++) {
				if (jobs.front() == m_order[stage][i] && i + 2 < jobs.size()) {
					front = { i, i + 1, i + 2 };
				} else if (jobs.back() == m_order[stage][i] && i >= 2) {
					back = { i, i - 1, i - 2 };
					break;
				}
			}
			if (std::ranges::any_of(front, [](const index_t i) { return i == null_index; })) {
				continue;
			}
			if (std::ranges::any_of(back, [](const index_t i) { return i == null_index; })) {
				continue;
			}
			moves.push_back(NeighborhoodMove{{{front[0], front[1]}}});
			moves.push_back(NeighborhoodMove{{{front[0], front[1]}, {front[1], front[2]}}});
			moves.push_back(NeighborhoodMove{{{front[0], front[2]}}});

			if (jobs.size() > 3) {
				moves.push_back(NeighborhoodMove{{{back[0], back[1]}}});
				moves.push_back(NeighborhoodMove{{{back[0], back[1]}, {back[1], back[2]}}});
				moves.push_back(NeighborhoodMove{{{back[0], back[2]}}});
			}
		}

		uniquify(moves);
		return moves;
    }

    std::vector<NeighborhoodMove> ScheduleGraph::ict_moves(const index_t stage) const 
	{
        SL_ASSERT(m_critical_blocks.contains(stage));
		
		std::vector<NeighborhoodMove> moves;
		const auto& blocks = m_critical_blocks.at(stage);
		for (const auto& [stage, jobs] : blocks) {
			if (jobs.size() < 2) { 
				continue; 
			}
			index_t begin{null_index}, end{null_index};
			for (size_t i = 0; i < m_order[stage].size(); i++) {
				if (jobs.front() == m_order[stage][i]) {
					begin = i;
				} else if (jobs.back() == m_order[stage][i]) {
					end = i;
					break;
				}
			}
			SL_ASSERT(begin != null_index);
			SL_ASSERT(end != null_index);

			std::vector<NeighborhoodMove::Swap> swaps;
			for (size_t i = begin; i < end; i += 2) {
				swaps.push_back({i, i + 1});
			}
			moves.push_back({std::move(swaps)});
		}

		uniquify(moves);
		return moves;
    }

	std::vector<NeighborhoodMove> ScheduleGraph::adjacent_moves(const index_t stage) const
	{
		if (m_jobs.empty()) { return {}; }

		std::vector<NeighborhoodMove> moves;
		const size_t n = m_jobs.size();
		moves.reserve(n - 1);
		for (size_t i = 0; i < n - 1; i++) {
			moves.push_back({{{i, i + 1}}});
		}
		return moves;
	}

    std::vector<NeighborhoodMove> ScheduleGraph::all_moves(const index_t stage) const
    {
		std::vector<NeighborhoodMove> moves;
		const size_t n = m_jobs.size();;
		moves.reserve(n * (n - 1) / 2); // exactly \sum{i=1}{n} i elements
		for (index_t i = 0; i < n; i++) {
			for (index_t j = i + 1; j < n; j++) {
				moves.push_back({{{i, j}}});
			}
		}
		return moves;
    }

    std::vector<NeighborhoodMove> ScheduleGraph::hybrid_n5_moves(const index_t stage) const {
        if (stage == 0) {
			return adjacent_moves(stage);
		} 
		return n5_moves(stage);
    }


	auto ScheduleGraph::dump(const ::sl::nnull_shared_ptr<const ProductionLine>& prod_line) const -> std::expected<toml::table, Error>
	{
		// treat as const (even though it is not) to avoid forcing user to manually update cp before dump
		(const_cast<ScheduleGraph*>(this))->update_critical_path();

		toml::array t_stages;
		for (size_t i = 0; i < prod_line->stage_count(); i++) {
			const Stage& stage = prod_line->at(i);
			toml::table t_stage;
			t_stage.insert("name", stage.name());
			t_stage.insert("index", static_cast<int64_t>(i));
			toml::array t_machines;
			for (size_t j = 0; j < stage.machine_count(); j++) {
				const Machine& m = stage.machine(j);
				toml::table t_m = toml::table{
					{"name", m.name()},
					{"index", static_cast<int64_t>(j)},
					{"v", m.speed()},
				};
				t_machines.push_back(std::move(t_m));
			}
			t_stage.insert("machines", std::move(t_machines));
			t_stages.push_back(std::move(t_stage));
		}
		toml::array t_jobs;
		for (size_t i = 0; i < m_jobs.size(); i++) {
			const Job& job = m_jobs[i];
			toml::array t_tasks;
			for (size_t s = 0; s < prod_line->stage_count(); s++) {
				const Task& task = job.task_at(s);
				toml::table t_task = toml::table{
					{ "stage-index", static_cast<int64_t>(s) },
					{ "s", task.setup_time() },
					{ "p", task.processing_time() },
				};
				t_tasks.push_back(std::move(t_task));
			}
			toml::table t_job = toml::table{
				{ "name", job.name() },
				{ "index", static_cast<int64_t>(i) },
				{ "release", job.release_date() },
				{ "due", job.due_date() },
				{ "weight", job.weight() },
				{ "tasks", std::move(t_tasks) },
			};
			t_jobs.push_back(std::move(t_job));
		}
		toml::table t_env = toml::table{
			{ "stage-count", static_cast<int64_t>(prod_line->stage_count()) },
			{ "job-count", static_cast<int64_t>(m_jobs.size()) },
			{ "stages", std::move(t_stages) },
			{ "jobs", std::move(t_jobs) },
		};

		toml::array t_schedule;
		for (size_t i = 0; i < m_graph.size(); i++) {
			const Stage& stage = prod_line->at(i);
			toml::array t_stage_schedule;
			for (const auto& [j, node] : m_graph[i]) {
				SL_SOFT_ASSERT(node.machine_index() < stage.machine_count(), ErrorCode::DOMAIN_ERROR, "machine [{}] out of bounds [0,{})", node.machine_index(), stage.machine_count());
				toml::table t_task = toml::table{
					{"name", m_jobs[node.job_index()].name()},
					{"index", static_cast<int64_t>(node.job_index())},
					{"machine", stage.machine(node.machine_index()).name()},
					{"setup-start", node.job().setup_start},
					{"start", node.job().start},
					{"finish", node.makespan()},
					{"s", node.job().setup},
					{"p", node.job().p},
					{"critical", node.is_critical()},
					{"slack", std::min(0.0, node.slack())}
				};
				t_stage_schedule.push_back(std::move(t_task));
			}
			t_schedule.push_back(toml::table{
				{"stage", stage.name()},
				{"tasks", std::move(t_stage_schedule)}
				});
		}


		return toml::table{
			{"environment", std::move(t_env)},
			{"schedule", std::move(t_schedule)}
		};
	}

	const SGNode& ScheduleGraph::from_position(const SGNode::Position& position) const {
		if (!is_position_valid(position)) { return null_node; }
		return m_graph.at(position.row).at(position.col);
	}

	SGNode& ScheduleGraph::from_position(const SGNode::Position& position) {
		if (!is_position_valid(position)) { return null_node; }
		return m_graph.at(position.row).at(position.col);
	}

	bool ScheduleGraph::is_position_valid(const SGNode::Position& position) const
	{
		return 
			!m_graph.empty() && 
			position != SGNode::null_pos &&
			position.row < m_graph.size() && 
			position.col < m_graph[position.row].size();
	}

	bool ScheduleGraph::dfs_critical_path(CriticalPath& path, const SGNode& start) const {
		if (start.position() == SGNode::null_pos || !start.is_critical()) {
			return false;
		}
		const auto [i, j] = start.position();
		if (start.down() == SGNode::null_pos && start.right() == SGNode::null_pos) {
			path[i][j] = true;
			return true; // no successor -> must be the finishing node
		}
		SL_ASSERT(i < path.size(), "i = {}", i);
		SL_ASSERT(path[i].contains(j), "(i, j) = ({}, {})", i, j);
		const bool on_path = dfs_critical_path(path, down(start)) || dfs_critical_path(path, right(start));
		path[i][j] = on_path;
		return on_path;
	}

	void ScheduleGraph::update_critical_path()
	{
		if (m_graph.empty()) { return; }
		if (m_critical_path_cached && m_caching_enabled) { return; }

		for (auto& stage : m_graph) {
			for (auto& [_, node] : stage) {
				node.reset_critical_path();
			}
		}

		// find max makespan node
		index_t Cmax_node_index = 0;
		time_t max_makespan = 0.0;
		for (auto& [j, node] : m_graph.back()) {
			if (node.makespan() > max_makespan) {
				max_makespan = node.makespan();
				Cmax_node_index = j;
			}
		}

		struct QueuedNode {
			SGNode* node;
			time_t time;
		};
		
		// backtrack
		std::queue<QueuedNode> node_queue; // time received from child

		CriticalPath critical_blocks(m_graph.size(), std::unordered_map<index_t, bool>{});
		
		auto push_children = [&node_queue, this](const SGNode& node) -> void {
			const time_t time = node.job().setup_start;
			if (node.left() != SGNode::null_pos) {
				node_queue.push({&left(node), time});
			}
			if (node.up() != SGNode::null_pos) {
				node_queue.push({&up(node), time});
			}
		};
		
		node_queue.push({&m_graph.back().at(Cmax_node_index), max_makespan});

		while (!node_queue.empty()) {
			SL_ASSERT(node_queue.front().node);

			auto [current, time] = std::move(node_queue.front());
			node_queue.pop();
			
			const auto node_pos = current->position();
			const auto& [stage, task] = node_pos;

			if (*current == null_node || !is_position_valid(node_pos)) { 
				continue; 
			}

			SL_ASSERT(node_pos.row < m_graph.size());
			SL_ASSERT(m_graph[stage].contains(task));
			
			current->critical_path_backward(time);
			
			if (current->is_critical()) {
				critical_blocks[stage].insert({task, false});
				push_children(*current);
			}
		}

		// find starting nodes
		for (const auto& [stage, node] : m_graph.front()) {
			if (node.left() == SGNode::null_pos) {
				dfs_critical_path(critical_blocks, node);
			}
		}

		m_critical_blocks.clear();
		for (size_t s = 0; s < critical_blocks.size(); s++) {
			const auto& row = critical_blocks[s];
			SL_ASSERT(!row.empty());
			std::vector<index_t> tasks = std::ranges::to<std::vector>(row | std::views::keys);
			std::ranges::sort(tasks);
			std::vector<index_t> buffer;
			buffer.push_back(tasks[0]);
			for (size_t i = 1; i < row.size(); i++) {
				if (row.at(tasks[i])) {
					buffer.push_back(tasks[i]);
					// if (tasks[i] - tasks[i - 1] == 1) {
					// 	buffer.push_back(tasks[i]);
					// } else {
					// 	m_critical_blocks[s].emplace_back(s, std::move(buffer));
					// 	buffer.clear();
					// 	buffer.push_back(tasks[i]);
					// }
				}
			}
			m_critical_blocks[s].emplace_back(s, std::move(buffer));
		}

		// critical_blocks_vec = std::ranges::to<std::vector>(critical_blocks_vec
		// 	| std::views::filter([](const nnull_shared_ptr<CriticalBlock>& block) -> bool { return !block->jobs.empty(); })
		// 	| std::views::reverse
		// );

		// for (auto& block : critical_blocks_vec) {
		// 	std::ranges::reverse(block->jobs);
		// }

		// m_critical_blocks.clear();
		// for (const nnull_shared_ptr<CriticalBlock>& block : critical_blocks_vec) {
		// 	m_critical_blocks[block->stage].emplace_back(*block);
		// }

		// // there is some nasty bug in the logic above that duplicates blocks
		// // I'm kinda too tired to debug this, so we remove the duplicates
		// // TODO: actually fix the issue
		// for (auto& [stage, block] : m_critical_blocks) {
		// 	std::ranges::stable_sort(block);
		// 	const auto [first, last] = std::ranges::unique(block);
		// 	block.erase(first, last);
		// }

		m_critical_path_cached = true;
	}

} // namespace sl::_internal
