#include <schedulib/schedule/schedule-graph.hpp>

#include <expected>
#include <queue>

#include <schedulib/util/macros.hpp>
#include <schedulib/util/error.hpp>


namespace sl::_internal
{

	ScheduleGraph::ScheduleGraph(const size_t stage_count, const std::vector<Job>& jobs)
		: m_graph(stage_count, std::unordered_map<index_t, SGNode>{}), m_jobs(jobs)
	{
	}

	// @return task finish time
	auto ScheduleGraph::add_task(const index_t stage_index, const index_t job_index, const index_t predecessor_job_index, const index_t machine_index, const time_t p) -> std::expected<time_t, Error>
	{
		m_cp_cached = false;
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
		const time_t r_up = (stage_index > 0) ? m_graph[stage_index - 1][job_index].data.finish : 0;
		const time_t r_pred = (predecessor_job_index != null_index) ? stage[predecessor_job_index].data.finish : 0;
		const time_t r = std::max(std::max(r_up, r_pred), job.release_date());

		// setup time
		time_t s =
			(predecessor_job_index != null_index)
			? Job::setup_time(m_jobs[predecessor_job_index], job, stage_index)
			: Job::setup_time(job, stage_index);

		const time_t gap =
			(predecessor_job_index != null_index)
			? r - (stage[predecessor_job_index].data.finish)
			: 0; // TODO: start setup at t=0

		// purely for visual purposes
		// while generating data, set release earlier (to start early setup) 
		const time_t remaining_s = std::max(s - gap, static_cast<time_t>(0)); // we setup the next job while waiting

		// makespan
		const time_t cmax_up = (stage_index > 0) ? m_graph[stage_index - 1][job_index].makespan : 0;
		const time_t cmax_pred = (predecessor_job_index != null_index) ? stage[predecessor_job_index].makespan : 0;
		const time_t makespan = std::max(std::max(cmax_up, cmax_pred), job.release_date()) + remaining_s + p;

		const time_t finish = r + remaining_s + p;

		stage.emplace(job_index, SGNode{
			.job_index = job_index,
			.predecessor = predecessor_job_index,
			.makespan = makespan,
			.machine_index = machine_index,
			.data = JobData {
				.p = p,
				.setup = s,
				.setup_start = r - (s - remaining_s),
				.start = r,
				.finish = finish,
			},
		});

		return finish;
	}


	std::expected<time_t, Error> ScheduleGraph::makespan_at(const index_t stage_index, const index_t job_index) const
	{
		SL_SOFT_ASSERT(stage_index < m_graph.size(), ErrorCode::DOMAIN_ERROR, "stage [{}] out of bounds [0,{})", stage_index, m_graph.size());
		SL_SOFT_ASSERT(job_index < m_jobs.size(), ErrorCode::DOMAIN_ERROR, "job [{}] of out bounds [0,{})", job_index, m_jobs.size());

		const auto node_itr = m_graph[stage_index].find(job_index);
		
		SL_SOFT_ASSERT(node_itr != m_graph[stage_index].end(), ErrorCode::DOMAIN_ERROR, "job [{}] not found at stage [{}]", job_index, stage_index);

		const SGNode& node = node_itr->second;
		return node.data.finish;
	}

	std::expected<time_t, Error> ScheduleGraph::tardiness_at(const index_t job_index) const
	{
		SL_SOFT_ASSERT(!m_graph.empty(), ErrorCode::TARGET_EMPTY, "schedule graph is empty");
		SL_SOFT_ASSERT(job_index < m_jobs.size(), ErrorCode::DOMAIN_ERROR, "job [{}] of out bounds [0,{})", job_index, m_jobs.size());
	
		const size_t stage_index = m_graph.size() - 1;
		const auto node_itr = m_graph[stage_index].find(job_index);
		if (node_itr == m_graph[stage_index].end()) {
			const std::string err_message = std::format("job '{}' not found at stage '{}'", job_index, stage_index);
			SL_INTERNAL_ERROR("{}", err_message);
			return std::unexpected<Error>(Error(ErrorCode::DOMAIN_ERROR, err_message));;
		}

		const SGNode& node = node_itr->second;
		return m_jobs[job_index].weight() * std::max(node.data.finish - m_jobs[job_index].due_date(), static_cast<time_t>(0));
	}


	auto ScheduleGraph::dump(const ::sl::nnull_shared_ptr<const ProductionLine>& prod_line) const -> std::expected<toml::table, Error>
	{
		SL_SOFT_ASSERT(prod_line, ErrorCode::NULL_VARIABLE, "production line is null");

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
			toml::table t_job = toml::table{
				{ "name", job.name() },
				{ "index", static_cast<int64_t>(i) },
				{ "release", job.release_date() },
				{ "due", job.due_date() },
				{ "weight", job.weight() },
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
				SL_SOFT_ASSERT(node.machine_index < stage.machine_count(), ErrorCode::DOMAIN_ERROR, "machine [{}] out of bounds [0,{})", node.machine_index, stage.machine_count());
				toml::table t_task = toml::table{
					{"name", m_jobs[node.job_index].name()},
					{"index", static_cast<int64_t>(node.job_index)},
					{"machine", stage.machine(node.machine_index).name()},
					{"setup-start", node.data.setup_start},
					{"start", node.data.start},
					{"finish", node.data.finish},
					{"s", node.data.setup},
					{"p", node.data.p},
					{"critical", node.critical_path.is_critical},
					{"slack", std::min(0.f, node.critical_path.slack)}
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


	struct NodePos { 
		const index_t row {null_index};
		const index_t col {null_index};
		const time_t time {0};

		NodePos(const index_t row, const index_t col, const time_t time)
			: row(row), col(col), time(time) {}

		NodePos left(const time_t new_time, const index_t predecessor) const {
			if (!valid()) { return NodePos(null_index, null_index, 0.f); }
			return NodePos(row, predecessor, new_time);
		} 

		NodePos up(const time_t new_time) const {
			if (!valid()) { return NodePos(null_index, null_index, 0.f); }
			return NodePos(row > 0 ? row - 1 : null_index, col, new_time);
		}
		
		inline bool valid() const { 
			return row != null_index && col != null_index;
		}
	};

	void ScheduleGraph::update_critical_path()
	{
		if (m_graph.empty()) { return; }
		if (m_cp_cached) { return; }

		// find max makespan node
		index_t Cmax_node_index = 0;
		float max_makespan = 0.f;
		for (auto& [j, node] : m_graph.back()) {
			if (node.data.finish > max_makespan) {
				max_makespan = node.data.finish;
				Cmax_node_index = j;
			}
		}
		
		// backtrack
		std::queue<NodePos> node_queue;

		auto add_left_up = [&node_queue, this](const NodePos& node, const time_t time, const index_t pred) -> void {
			SL_ASSERT(node.valid());
			SL_ASSERT(node.row < m_graph.size());
			SL_ASSERT(m_graph[node.row].contains(node.col));
			node_queue.push(node.left(time, pred));
			node_queue.push(node.up(time));
		};
		
		node_queue.push(NodePos(m_graph.size() - 1, Cmax_node_index, max_makespan));

		while (!node_queue.empty()) {
			NodePos node_pos = node_queue.front(); node_queue.pop();
			if (!node_pos.valid()) { continue; }
			const index_t i = node_pos.row;
			const index_t j = node_pos.col;
			SL_ASSERT(i < m_graph.size());
			SL_ASSERT(m_graph[i].contains(j));
			SGNode& node = m_graph[i][j];
			const time_t finish = node_pos.time;
			const time_t slack = finish - node.data.finish;
			const time_t start = node.data.start + slack;
			node.critical_path = CriticalPath {
				.post_start = start,
				.post_finish = finish,
				.slack = slack,
				.is_critical = slack <= 0, // this job might have started setup early
			};
			
			if (node.critical_path.is_critical) {
				add_left_up(node_pos, node.data.setup_start, node.predecessor);
			}
		}

		m_cp_cached = true;
	}

} // namespace sl::_internal
