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
		: m_stage_count(stage_count)
		, m_graph(stage_count, std::unordered_map<index_t, SGNode>{})
		, m_jobs(jobs)
		, m_order(stage_count, std::ranges::to<std::vector>(order))
		, null_node(null_index, null_index, null_index, SGNode::JobData(0, 0, 0, 0, 0, Job(0, "", 0, 0, 0)), SGNode::Position{}, null_index, stage_count)
	{}

	// @return task finish time
	auto ScheduleGraph::add_task(const index_t stage_index, const index_t job_index, const index_t predecessor_job_index, const index_t machine_index, const time_t p) -> std::expected<time_t, Error>
	{
		m_critical_path_cached = false;
		SL_SOFT_ASSERT(job_index != null_index, ErrorCode::NULL_INDEX, "job index is null");
		SL_SOFT_ASSERT(stage_index < m_stage_count, ErrorCode::DOMAIN_ERROR, "stage [{}] out of bounds [0,{})", stage_index, m_stage_count);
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
		
		const auto it = std::ranges::find(m_order[stage_index], job_index);
		const size_t in_order_index = std::distance(m_order[stage_index].begin(), it);
		
		SGNode new_node(job_index, stage_index, machine_index, std::move(job_data), std::move(pred_pos), in_order_index, m_stage_count);
		if (pred_pos != SGNode::null_pos) {
			m_graph.at(pred_pos.row).at(pred_pos.col).set_successor(new_node.position());
		}
		new_node.critical_path_forward(r, finish);
		const auto status = stage.emplace(job_index, std::move(new_node));
		SL_ASSERT(status.second, "node already exists");

		return finish;
	}


	void ScheduleGraph::clear_stages(const index_t first_cleared_stage, const std::span<const index_t> order)
	{
		if (first_cleared_stage >= m_stage_count) {
			SL_INTERNAL_ERROR("Clearing stage [{}] out of bounds [0,{})", first_cleared_stage, m_stage_count);
			return;
		}

		for (index_t i = first_cleared_stage; i < m_stage_count; i++) {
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
		SL_SOFT_ASSERT(stage_index < m_stage_count, ErrorCode::DOMAIN_ERROR, "stage [{}] out of bounds [0,{})", stage_index, m_stage_count);
		SL_SOFT_ASSERT(job_index < m_jobs.size(), ErrorCode::DOMAIN_ERROR, "job [{}] of out bounds [0,{})", job_index, m_jobs.size());

		const auto node_itr = m_graph[stage_index].find(job_index);
		
		SL_SOFT_ASSERT(node_itr != m_graph[stage_index].end(), ErrorCode::DOMAIN_ERROR, "job [{}] not found at stage [{}]", job_index, stage_index);

		const SGNode& node = node_itr->second;
		return node.makespan();
	}

	double ScheduleGraph::makespan() const
	{
		if (m_graph.empty()) { return 0; }

		const size_t last_stage = m_stage_count - 1;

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
	
		const size_t stage_index = m_stage_count - 1;
		const auto node_itr = m_graph[stage_index].find(job_index);
		SL_SOFT_ASSERT(node_itr != m_graph[stage_index].end(), ErrorCode::DOMAIN_ERROR, "job '{}' not found at stage '{}'", job_index, stage_index);

		const SGNode& node = node_itr->second;
		return node.tardiness();
	}

	double ScheduleGraph::tardiness() const
	{
		if (m_graph.empty()) { return 0; }
		const size_t last_stage = m_stage_count - 1;
		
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
		SL_ASSERT(stage < m_stage_count);
		SL_ASSERT(m_critical_blocks.size() == m_stage_count, "critical blocks not initialized");
		
		const auto& row = m_graph[stage];
		std::vector<NeighborhoodMove> moves;
		const auto& jobs = m_critical_blocks.at(stage).jobs;
		if (jobs.size() < 2) {
			return {};
		} else if (jobs.size() == 2) {
			NeighborhoodMove::Swap swap = {row.at(jobs.front()).in_order_index(), row.at(jobs.back()).in_order_index()};
			moves.push_back({{swap}});
		} else {
			const SGNode* current = &row.at(jobs.front());
			const SGNode* end = &row.at(jobs.back());
			SL_ASSERT(end != &null_node);
			while (current != end && current->is_critical()) {
				const SGNode* next = &node_at(current->right());
				if (!next->is_critical()) { break; }
				NeighborhoodMove::Swap swap = {current->in_order_index(), next->in_order_index()};
				moves.push_back({{std::move(swap)}});
				current = next;
			}
		}
		return moves;
		// const auto& blocks = m_critical_blocks.at(stage);
		// for (const auto& [stage, jobs] : blocks) {
		// 	if (jobs.size() < 2) { 
		// 		continue; 
		// 	}
		// 	index_t begin{null_index}, end{null_index};
		// 	for (size_t i = 0; i < m_order[stage].size(); i++) {
		// 		if (jobs.front() == m_order[stage][i]) {
		// 			begin = i;
		// 		} else if (jobs.back() == m_order[stage][i]) {
		// 			end = i;
		// 		}
		// 	}
		// 	SL_ASSERT(begin != null_index);
		// 	SL_ASSERT(end != null_index);
			
		// 	if (begin > end) {
		// 		std::swap(begin, end);
		// 	}

		// 	std::vector<NeighborhoodMove::Swap> swaps;
		// 	swaps.reserve(end - begin - 1);
		// 	for (const index_t i : std::views::iota(begin, end)) {
		// 		swaps.push_back({i, i + 1});
		// 	}
		// 	moves.push_back({std::move(swaps)});
		// }

		// uniquify(moves);
		// return moves;
    }

	std::vector<NeighborhoodMove> ScheduleGraph::n5_moves(const index_t stage) const
	{
		SL_ASSERT(stage < m_stage_count);
		SL_ASSERT(m_critical_blocks.size() == m_stage_count, "critical blocks not initialized");
		
		const auto& row = m_graph[stage];
		std::vector<NeighborhoodMove> moves;
		const auto& jobs = m_critical_blocks.at(stage).jobs;
		if (jobs.size() < 2) {
			return {};
		} else if (jobs.size() == 2) {
			const SGNode& front = row.at(jobs.front());
			const SGNode& back = row.at(jobs.back());
			if (front.is_critical() && back.is_critical()) {
				NeighborhoodMove::Swap swap = {front.in_order_index(), back.in_order_index()};
				moves.push_back({{swap}});
			}
		} else {
			const SGNode& front = row.at(jobs.front());
			const SGNode& front2 = node_at(front.right());
			const SGNode& back = row.at(jobs.back());
			const SGNode& back2 = node_at(back.left());
			if (front.is_critical() && front2.is_critical()) {
				NeighborhoodMove::Swap swap = {front.in_order_index(), front2.in_order_index()};
				moves.push_back({{std::move(swap)}});
			}
			if (back.is_critical() && back2.is_critical()) {
				NeighborhoodMove::Swap swap = {back.in_order_index(), back2.in_order_index()};
				moves.push_back({{std::move(swap)}});
			}
		}
		return moves;

		// for (const auto& jobs : m_critical_blocks.at(stage).jobs) {
		// 	if (jobs.size() < 2) { 
		// 		continue; 
		// 	}
		// 	NeighborhoodMove::Swap left_swap { null_index, null_index };
		// 	NeighborhoodMove::Swap right_swap { null_index, null_index };
		// 	for (size_t i = 0; i < m_order[stage].size(); i++) {
		// 		if (jobs.front() == m_order[stage][i]) {
		// 			left_swap = { i, i + 1 };
		// 		} else if (jobs.back() == m_order[stage][i]) {
		// 			SL_ASSERT(i > 0);
		// 			right_swap = { i, i - 1 };
		// 		}
		// 	}
		// 	moves.push_back({{left_swap}});
		// 	if (jobs.size() > 2) {
		// 		moves.push_back({{right_swap}});
		// 	}
		// }

		// uniquify(moves);
		// return moves;
	}

	std::vector<NeighborhoodMove> ScheduleGraph::ecet_moves(const index_t stage) const
	{
		SL_ASSERT(stage < m_stage_count);
		SL_ASSERT(m_critical_blocks.size() == m_stage_count, "critical blocks not initialized");

		const auto& row = m_graph[stage];
		std::vector<NeighborhoodMove> moves;
		const auto& jobs = m_critical_blocks.at(stage).jobs;
		if (jobs.size() < 2) {
			return {};
		} else if (jobs.size() == 2) {
			const SGNode& front = row.at(jobs.front());
			const SGNode& back = row.at(jobs.back());
			if (front.is_critical() && back.is_critical()) {
				NeighborhoodMove::Swap swap = {front.in_order_index(), back.in_order_index()};
				moves.push_back({{swap}});
			}
		} else {
			const SGNode& front = row.at(jobs.front());
			const SGNode& front2 = node_at(front.right());
			const SGNode& back = row.at(jobs.back());
			const SGNode& back2 = node_at(back.left());
			if (front.is_critical() && front2.is_critical()) {
				NeighborhoodMove::Swap swap = {front.in_order_index(), front2.in_order_index()};
				moves.push_back({{std::move(swap)}});
			}
			if (back.is_critical() && back2.is_critical()) {
				NeighborhoodMove::Swap swap = {back.in_order_index(), back2.in_order_index()};
				moves.push_back({{std::move(swap)}});
			}
			if (front.is_critical() && front2.is_critical() && back.is_critical() && back2.is_critical()) {
				NeighborhoodMove::Swap first_swap = {front.in_order_index(), front2.in_order_index()};
				NeighborhoodMove::Swap second_swap = {back.in_order_index(), back2.in_order_index()};
				moves.push_back({{std::move(first_swap), std::move(second_swap)}});
			}
		}
		return moves;

		// const auto& blocks = m_critical_blocks.at(stage);
		// for (const auto& [stage, jobs] : blocks) {
		// 	if (jobs.size() < 2) { 
		// 		continue; 
		// 	}
		// 	NeighborhoodMove::Swap left_swap { null_index, null_index };
		// 	NeighborhoodMove::Swap right_swap { null_index, null_index };
		// 	for (size_t i = 0; i < m_order[stage].size(); i++) {
		// 		if (jobs.front() == m_order[stage][i]) {
		// 			left_swap = { i, i + 1 };
		// 		} else if (jobs.back() == m_order[stage][i]) {
		// 			SL_ASSERT(i > 0);
		// 			right_swap = { i, i - 1 };
		// 		}
		// 	}
		// 	if (jobs.size() > 2) {
		// 		moves.push_back({{left_swap, right_swap}});
		// 	} else {
		// 		moves.push_back({{left_swap}});
		// 	}
		// }

		// uniquify(moves);
		// return moves;
	}

    std::vector<NeighborhoodMove> ScheduleGraph::ce3p_moves(const index_t stage) const
    {
		SL_ASSERT(stage < m_stage_count);
		SL_ASSERT(m_critical_blocks.size() == m_stage_count, "critical blocks not initialized");
		
		const auto& row = m_graph[stage];
		std::vector<NeighborhoodMove> moves;
		const auto& jobs = m_critical_blocks.at(stage).jobs;
		if (jobs.size() < 3) {
			return {};
		} else if (jobs.size() == 3) {
			NeighborhoodMove::Swap swap = {row.at(jobs.front()).in_order_index(), row.at(jobs.back()).in_order_index()};
			moves.push_back({{swap}});
		} else {
			/* front */ do {
				const SGNode* current = &row.at(jobs.front());
				SL_ASSERT(current != &null_node);
				const index_t first = current->in_order_index();

				current = &node_at(current->right());
				if (current == &null_node) { break; }
				const index_t second = current->in_order_index();
				moves.push_back(NeighborhoodMove{.swaps={{first, second}}});

				current = &node_at(current->right());
				if (current == &null_node) { break; }
				const index_t third = current->in_order_index();
				moves.push_back(NeighborhoodMove{.swaps={{first, third}, {first, second}}});
				moves.push_back(NeighborhoodMove{.swaps={{first, third}}});
			} while (false); 
			/* back */ do {
				const SGNode* current = &row.at(jobs.back());
				SL_ASSERT(current != &null_node);
				const index_t first = current->in_order_index();

				current = &node_at(current->left());
				if (current == &null_node) { break; }
				const index_t second = current->in_order_index();
				moves.push_back(NeighborhoodMove{.swaps={{first, second}}});
				
				current = &node_at(current->left());
				if (current == &null_node) { break; }
				const index_t third = current->in_order_index();
				moves.push_back(NeighborhoodMove{.swaps={{first, third}, {first, second}}});
				moves.push_back(NeighborhoodMove{.swaps={{first, third}}});
			} while (false);
		}
		return moves;

		// std::vector<NeighborhoodMove> moves;
		// const auto& blocks = m_critical_blocks.at(stage);
		// for (const auto& [stage, jobs] : blocks) {
		// 	if (jobs.size() < 3) {
		// 		continue; 
		// 	}
		// 	std::array<index_t, 3> front; front.fill(null_index);
		// 	std::array<index_t, 3> back; back.fill(null_index);
		// 	std::pair<size_t, size_t> left_swap { null_index, null_index };
		// 	std::pair<size_t, size_t> right_swap { null_index, null_index };
		// 	for (size_t i = 0; i < m_order[stage].size(); i++) {
		// 		if (jobs.front() == m_order[stage][i] && i + 2 < jobs.size()) {
		// 			front = { i, i + 1, i + 2 };
		// 		} else if (jobs.back() == m_order[stage][i] && i >= 2) {
		// 			back = { i, i - 1, i - 2 };
		// 		}
		// 	}
		// 	if (std::ranges::any_of(front, [](const index_t i) { return i == null_index; })) {
		// 		continue;
		// 	}
		// 	if (std::ranges::any_of(back, [](const index_t i) { return i == null_index; })) {
		// 		continue;
		// 	}
		// 	moves.push_back(NeighborhoodMove{{{front[0], front[1]}}});
		// 	moves.push_back(NeighborhoodMove{{{front[0], front[1]}, {front[1], front[2]}}});
		// 	moves.push_back(NeighborhoodMove{{{front[0], front[2]}}});

		// 	if (jobs.size() > 3) {
		// 		moves.push_back(NeighborhoodMove{{{back[0], back[1]}}});
		// 		moves.push_back(NeighborhoodMove{{{back[0], back[1]}, {back[1], back[2]}}});
		// 		moves.push_back(NeighborhoodMove{{{back[0], back[2]}}});
		// 	}
		// }

		// uniquify(moves);
		// return moves;
    }

    std::vector<NeighborhoodMove> ScheduleGraph::ict_moves(const index_t stage) const 
	{
        SL_ASSERT(stage < m_stage_count);
		SL_ASSERT(m_critical_blocks.size() == m_stage_count, "critical blocks not initialized");
		
		const auto& row = m_graph[stage];
		std::vector<NeighborhoodMove> moves;
		const auto& jobs = m_critical_blocks.at(stage).jobs;
		if (jobs.size() < 2) {
			return {};
		} else if (jobs.size() == 2) {
			NeighborhoodMove::Swap swap = {row.at(jobs.front()).in_order_index(), row.at(jobs.back()).in_order_index()};
			moves.push_back({{swap}});
		} else {
			const SGNode* current = &row.at(jobs.front());
			const SGNode* end = &row.at(jobs.back());
			SL_ASSERT(end != &null_node);
			while (current != end && current->is_critical()) {
				const SGNode* next = &node_at(current->right());
				if (!next->is_critical()) { break; }
				NeighborhoodMove::Swap swap = {current->in_order_index(), next->in_order_index()};
				moves.push_back({{std::move(swap)}});
				if (next == end) {
					break;
				}
				current = &node_at(next->right());
			}
		}
		return moves;
		
		// std::vector<NeighborhoodMove> moves;
		// const auto& blocks = m_critical_blocks.at(stage);
		// for (const auto& [stage, jobs] : blocks) {
		// 	if (jobs.size() < 2) {
		// 		continue; 
		// 	}
		// 	index_t begin{null_index}, end{null_index};
		// 	for (size_t i = 0; i < m_order[stage].size(); i++) {
		// 		if (jobs.front() == m_order[stage][i]) {
		// 			begin = i;
		// 		} else if (jobs.back() == m_order[stage][i]) {
		// 			end = i;
		// 		}
		// 	}
		// 	SL_ASSERT(begin != null_index);
		// 	SL_ASSERT(end != null_index);
			
		// 	if (begin > end) {
		// 		std::swap(begin, end);
		// 	}

		// 	std::vector<NeighborhoodMove::Swap> swaps;
		// 	for (size_t i = begin; i < end; i += 2) {
		// 		swaps.push_back({i, i + 1});
		// 	}
		// 	moves.push_back({std::move(swaps)});
		// }

		// uniquify(moves);
		// return moves;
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
			std::vector<NeighborhoodMove> moves;
			for (size_t i = 0; i < m_stage_count; i++) {
				moves.append_range(n5_moves(i));
			}
			uniquify(moves);
			return moves;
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
					{ "family-id", static_cast<int64_t>(task.family_uuid()) },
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
		for (size_t i = 0; i < m_stage_count; i++) {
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

	const SGNode& ScheduleGraph::node_at(const SGNode::Position& position) const {
		if (!is_position_valid(position)) { return null_node; }
		return m_graph.at(position.row).at(position.col);
	}

	SGNode& ScheduleGraph::node_at(const SGNode::Position& position) {
		if (!is_position_valid(position)) { return null_node; }
		return m_graph.at(position.row).at(position.col);
	}

	bool ScheduleGraph::is_position_valid(const SGNode::Position& position) const
	{
		return 
			!m_graph.empty() && 
			position != SGNode::null_pos &&
			position.row < m_stage_count && 
			position.col < m_graph[position.row].size();
	}

	bool ScheduleGraph::dfs_critical_path(CriticalPath& path, const SGNode& start) const {
		if (start.is_null()) {
			return false;
		}
		const auto [i, j] = start.position();
		if (start.down() == SGNode::null_pos && start.right() == SGNode::null_pos) {
			path[i][j] = true;
			return true; // no successor -> must be the finishing node
		} else if (!start.is_critical()) {
			return false;
		}
		SL_ASSERT(i < path.size(), "i = {}", i);
		SL_ASSERT(j < path[i].size(), "(i, j) = ({}, {}), size={}", i, j, path[i].size());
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
				node.user_set(false); // mark as not visited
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
		// std::priority_queue<QueuedNode, std::vector<QueuedNode>, decltype(cmp)> node_queue{cmp}; // time received from child
		std::queue<QueuedNode> node_queue{}; // time received from child

		CriticalPath critical_blocks(m_stage_count, std::vector<bool>(m_jobs.size(), false));
		
		auto push_children = [&node_queue, this](const SGNode& node) -> void {
			const time_t time = node.job().setup_start;
			if (node.left() != SGNode::null_pos) {
				SGNode& left_node = left(node);
				node_queue.push({&left_node, time});
			}
			if (node.up() != SGNode::null_pos) {
				SGNode& up_node = up(node);
				node_queue.push({&up_node, time});
			}
		};
		
		node_queue.push({&m_graph.back().at(Cmax_node_index), max_makespan});
		while (!node_queue.empty()) {
			SL_ASSERT(node_queue.front().node);

			const auto [current, time] = node_queue.front();
			node_queue.pop();
			
			const auto node_pos = current->position();
			const auto& [stage, task] = node_pos;

			if (current == &null_node || !is_position_valid(node_pos)) { 
				continue; 
			}

			SL_ASSERT(node_pos.row < m_stage_count);
			SL_ASSERT(m_graph[stage].contains(task));
			
			if (current->critical_path_backward(time) || !current->user_get<bool>()) {
				current->user_set(true);
				if (current->is_critical()) {
					push_children(*current);
				}
			}
		}

		// find starting nodes
		for (const auto& [stage, node] : m_graph.front()) {
			if (node.left() == SGNode::null_pos) {
				dfs_critical_path(critical_blocks, node);
			}
		}

		m_critical_blocks.clear();
		m_critical_blocks.reserve(m_stage_count);
		for (size_t i = 0; i < m_stage_count; i++) {
			m_critical_blocks.emplace_back(i);
		}
		for (size_t i = 0; i < critical_blocks.size(); i++) {
			std::vector<index_t> buffer;
			for (size_t j = 0; j < m_order[i].size(); j++) {
				if (critical_blocks[i][m_order[i][j]]) {
					// sometimes it may happen that there are two blocks of one element, in paths like
					// --+---+ 
					//   |   |    // <- double block
					//   |   |    // <- double block
					//   +---+---
					// we should, theoretically, check for it to prevent registering suboptimal swaps
					buffer.push_back(m_order[i][j]);
				}
			}
			m_critical_blocks[i].jobs = std::move(buffer);
		}
		// 	const auto& row = critical_blocks[s];
		// 	SL_ASSERT(!row.empty());
		// 	std::vector<index_t> buffer;
		// 	for (size_t i = 1; i < row.size(); i++) {
		// 		if (row.at(tasks[i])) {
		// 			
		// 			// but fuck it, we ball
		// 			buffer.push_back(tasks[i]);
		// 		}
		// 	}
		// 	m_critical_blocks[s].emplace_back(s, std::move(buffer));
		// }

		m_critical_path_cached = true;
	}

} // namespace sl::_internal
