#include <schedulib/schedule/schedule.hpp>

#include <filesystem>
#include <fstream>
#include <functional>
#include <ranges>

#include <schedulib/util/macros.hpp>
#include <schedulib/schedule/stage-scheduler.hpp>
#include <toml++/toml.hpp>


namespace sl
{
	
	Schedule::Schedule(const std::shared_ptr<const ProductionLine>& prod_line, const std::vector<Job>& jobs, const std::vector<index_t> job_order)
		: m_prod_line(prod_line)
		, m_jobs(jobs) // copy
		, m_schedule(job_order)
		, m_schedule_graph(prod_line->stage_count(), jobs)
	{
		if (m_jobs.size() != m_schedule.size()) {
			SL_FATAL(1, "Internal error: Job schedule does not match the job data: jobs.size()={}, schedule.size()={}", m_jobs.size(), m_schedule.size());
		}

		construct_graph();
	}

	time_t Schedule::tardiness() const
	{
		if (m_prod_line->stage_count() == 0) {
			return 0;
		}

		time_t sum = 0;
		for (index_t i : m_schedule) {
			sum += m_schedule_graph.tardiness_at(i);
		}
		return sum;
	}

	time_t Schedule::makespan() const 
	{
		if (m_prod_line->stage_count() == 0) {
			return 0;
		}

		const index_t last_stage = m_prod_line->stage_count() - 1; // asserted # > 0

		// last stage may contain multiple machines - search the entire stage
		time_t Cmax = std::numeric_limits<time_t>::min();
		for (const index_t job_index : m_schedule) {
			Cmax = std::max(Cmax, m_schedule_graph.makespan_at(last_stage, job_index));
		}

		return Cmax;

		// SL_ASSERT(m_jobs.size() == m_schedule.size());

		// if (m_schedule.empty() || m_prod_line->stage_count() == 0) {
		// 	return 0;
		// }

		// // obtain makespan from critical path
		// struct CmaxGraph#Node {
		// 	struct Predecessor {
		// 		size_t i{}, j{};
		// 	};
		// 	index_t job_index {};
		// 	time_t p {}; // processing time (accounted for machine speed)
		// 	index_t predecessor {_internal::_null_index};
		// 	time_t makespan {0}; // total time on this node
		// };

		// using namespace _internal;

		// std::vector<std::vector<CmaxGraphNode>> makespan_graph; 
		// makespan_graph.reserve(m_prod_line->stage_count());
		
		// // create makespan graph
		// for (size_t s /*stage*/ = 0; s < m_prod_line->stage_count(); s++) {
		// 	std::vector<CmaxGraphNode> row; 
		// 	row.reserve(m_schedule.size());

		// 	StageScheduler stage_scheduler(m_prod_line->at(s), s, &m_jobs);
		// 	// for (size_t i = 0; i < m_schedule.size(); i++) {
		// 	for (const size_t job_index : m_schedule) {
		// 		const auto [m, pred] = stage_scheduler.schedule_job(job_index, m_jobs[job_index].release_date);
		// 		const float normalized_p = m_jobs[job_index].task(s).processing_time() / m_prod_line->at(s).machine(m).speed;
		// 		row.emplace_back(CmaxGraphNode{
		// 			.job_index = job_index,
		// 			.p = normalized_p,
		// 			.predecessor = pred,
		// 		});
		// 	}
		// 	makespan_graph.emplace_back(std::move(row));
		// }

		// // find longest path
		// for (size_t i = 0; i < makespan_graph.size(); i++) {
		// 	for (const size_t j : m_schedule) {
		// 	// for (size_t j = 0; j < makespan_graph[i].size(); j++) {
		// 		const time_t up_p = 	(i > 0) ? makespan_graph[i - 1][j].makespan : 0;
		// 		const time_t left_p = 	(j > 0 && makespan_graph[i][j].predecessor != _null_index) ? makespan_graph[i][makespan_graph[i][j].predecessor].makespan : 0; // # machines >= 1
		// 		const time_t pred_p = std::max(up_p, left_p);
		// 		makespan_graph[i][j].makespan = pred_p + makespan_graph[i][j].p;
		// 	}
		// }

		// for (size_t i = 0; i < makespan_graph.size(); i++) {
		// 	for (size_t j = 0; j < makespan_graph[i].size(); j++) {
		// 		std::print("{:<2} ", makespan_graph[i][j].makespan);
		// 	}
		// 	std::println();
		// }

		// return makespan_graph.back().back().makespan;
	}


	void Schedule::dump_to_file(const std::string_view path)
	{
		const static std::function<void(std::ofstream& ofstr, toml::table&&)> toml_formatter = [](std::ofstream& ofstr, toml::table&& table) -> void { ofstr << toml::toml_formatter{table}; };
		const static std::function<void(std::ofstream& ofstr, toml::table&&)> yaml_formatter = [](std::ofstream& ofstr, toml::table&& table) -> void { ofstr << toml::yaml_formatter{table}; };
		const static std::function<void(std::ofstream& ofstr, toml::table&&)> json_formatter = [](std::ofstream& ofstr, toml::table&& table) -> void { ofstr << toml::json_formatter{table}; };
		const static std::map<std::string, std::function<void(std::ofstream& ofstr, toml::table&&)>> formatter_map = {
			{".toml", toml_formatter},
			{".yaml", yaml_formatter},
			{".yml",  yaml_formatter},
			{".json", json_formatter},
		};

		std::filesystem::path filename(path);
		std::ofstream fout(filename);

		toml::table table = m_schedule_graph.dump(m_prod_line);

		const std::string ext = filename.extension();
		auto it = formatter_map.find(ext);
		if (it == formatter_map.end()) {
			SL_ERROR("Could not save to file '{}'. Reason: '{}' file parser not available", filename.string(), ext);
			SL_INFO("Parsers available for files: {}", formatter_map | std::views::keys);
			return;
		} else {
			it->second(fout, std::move(table));
		}
	}


	void Schedule::construct_graph()
	{
		using namespace _internal;
		std::vector<time_t> stage_release_dates(m_schedule.size(), 0);
		for (const size_t job_index: m_schedule) {
			stage_release_dates[job_index] = m_jobs[job_index].release_date;
		}
				
		for (size_t s /*stage*/ = 0; s < m_prod_line->stage_count(); s++) {
			StageScheduler stage_scheduler(m_prod_line->at(s), s, &m_jobs);
			for (const size_t job_index : m_schedule) {
				const Job& job = m_jobs[job_index];
				const auto [m, pred] = stage_scheduler.schedule_job(job_index, stage_release_dates[job_index]);
				const float normalized_p = job.task(s).processing_time() / m_prod_line->at(s).machine(m).speed;
				const time_t finish = m_schedule_graph.add_task(s, job_index, pred, m, normalized_p);
				stage_release_dates[job_index] = finish;
			}
		}
	}
	
} // namespace sl
