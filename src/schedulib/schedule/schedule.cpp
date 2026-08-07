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
	
	Schedule::Schedule(const nnull_shared_ptr<const ProductionLine>& prod_line, const nnull_shared_ptr<const std::vector<Job>> jobs, const std::span<const index_t> job_order)
		: m_prod_line(prod_line)
		, m_jobs(jobs)
		, m_schedule(job_order.begin(), job_order.end())
		, m_schedule_graph(prod_line ? prod_line->stage_count() : 0, *jobs)
	{
		if (m_jobs->size() != m_schedule.size()) {
			SL_INTERNAL_ERROR("Schedule: Job schedule does not match the job data: jobs.size()={}, schedule.size()={}", m_jobs->size(), m_schedule.size());
			return;
		}

		construct_graph();
	}


	time_t Schedule::tardiness() const 
	{
		return m_tardiness;
	}

	time_t Schedule::makespan() const
	{
		return m_makespan;
	}

	std::vector<Job> Schedule::order() const 
	{
		std::vector<Job> jobs; jobs.reserve(m_schedule.size());
		for (const size_t i : m_schedule) {
			jobs.emplace_back(m_jobs->at(i));
		}
		return jobs;
	}

	
	void Schedule::dump_to_file(const std::string_view path) const
	{
		dump_to_file_impl(m_schedule_graph, path);
	}

	void Schedule::dump_to_stream(std::ostream& ostream, const FileType file_type) const
	{
		dump_to_stream_impl(m_schedule_graph, ostream, file_type);
	}


	void Schedule::update_tardiness()
	{
		if (m_prod_line->stage_count() == 0) {
			return;
		}

		time_t sum = 0;
		for (index_t i : m_schedule) {
			sum += m_schedule_graph.tardiness_at(i).value_or(0);
		}
		m_tardiness = sum;
	}

	void Schedule::update_makespan()
	{
		if (m_prod_line->stage_count() == 0) {
			return;
		}

		const index_t last_stage = m_prod_line->stage_count() - 1; // asserted # > 0

		// last stage may contain multiple machines - search the entire stage
		time_t Cmax = std::numeric_limits<time_t>::min();
		for (const index_t job_index : m_schedule) {
			Cmax = std::max(Cmax, m_schedule_graph.makespan_at(last_stage, job_index).value_or(Cmax));
		}

		m_makespan = Cmax;
	}


	void Schedule::construct_graph()
	{
		const std::vector<Job>& jobs = *m_jobs;

		std::vector<time_t> stage_release_dates(m_schedule.size(), 0);
		for (const size_t job_index: m_schedule) {
			stage_release_dates[job_index] = jobs[job_index].release_date();
		}
				
		using namespace sl::_internal;
		for (size_t s /*stage*/ = 0; s < m_prod_line->stage_count(); s++) {
			StageScheduler stage_scheduler(m_prod_line->at(s), s, jobs);
			for (const size_t job_index : m_schedule) {
				const Job& job = jobs[job_index];
				const auto schedule_result = stage_scheduler.schedule_job(job_index, stage_release_dates[job_index]);
				if (!schedule_result) {
					SL_INTERNAL_ERROR("Invalid schedule result: {}. Aborting schedule graph construction", schedule_result.error());
					return;
				}
				const auto [m, pred] = schedule_result.value();
				const float normalized_p = job.task_at(s).processing_time() / m_prod_line->at(s).machine(m).speed();
				const time_t finish = m_schedule_graph.add_task(s, job_index, pred, m, normalized_p).value_or(0);
				stage_release_dates[job_index] = finish;
			}
		}

		update_makespan();
		update_tardiness();
	}

	_internal::ScheduleGraph Schedule::reconstruct_graph(const _internal::ScheduleGraph& base_graph, const index_t start_stage, const std::span<const index_t> order)
	{
		using namespace sl::_internal;
		ScheduleGraph graph = base_graph;

		if (start_stage == 0) {
			return graph;
		}

		graph.clear_stages(start_stage);

		std::vector<const Job*> jobs; jobs.reserve(order.size());
		for (index_t i = 0; i < m_jobs->size(); i++) {
			jobs.emplace_back(&m_jobs->at(i));
		}

		const index_t stage_before = start_stage - 1;
		std::vector<time_t> stage_release_dates(order.size(), 0);
		for (const size_t job_index: order) {
			stage_release_dates[job_index] = base_graph.makespan_at(stage_before, job_index).value_or(m_jobs->at(job_index).release_date());
		}

		using namespace sl::_internal;
		for (size_t s /*stage*/ = start_stage; s < m_prod_line->stage_count(); s++) {
			StageScheduler stage_scheduler(m_prod_line->at(s), s, jobs);
			for (const size_t job_index : order) {
				const Job& job = *jobs[job_index];
				const auto schedule_result = stage_scheduler.schedule_job(job_index, stage_release_dates[job_index]);
				if (!schedule_result) {
					SL_INTERNAL_ERROR("Invalid schedule result: {}. Aborting schedule graph reconstruction", schedule_result.error());
					return graph;
				}
				const auto [m, pred] = schedule_result.value();
				const float normalized_p = job.task_at(s).processing_time() / m_prod_line->at(s).machine(m).speed();
				const time_t finish = graph.add_task(s, job_index, pred, m, normalized_p).value_or(0);
				stage_release_dates[job_index] = finish;
			}
		}
		
		return graph;
	}

	void Schedule::dump_to_file_impl(const _internal::ScheduleGraph& graph, const std::string_view path) const
	{
		const static std::map<std::string, FileType> formatter_map = {
			{".toml", FileType::TOML},
			{".yaml", FileType::YAML},
			{".yml",  FileType::YAML},
			{".json", FileType::JSON},
		};

		std::filesystem::path filename(path);
		std::ofstream fout(filename);

		const std::string ext = filename.extension();
		auto it = formatter_map.find(ext);
		if (it == formatter_map.end()) {
			SL_ERROR("'{}' file parser not available", ext);
			SL_INFO("Parsers available for file formats: {}", formatter_map | std::views::keys);
		} else {
			dump_to_stream_impl(graph, fout, it->second);
		}
	}

	void Schedule::dump_to_stream_impl(const _internal::ScheduleGraph& graph, std::ostream& ostream, const FileType file_type) const
	{
		const static std::function<void(std::ostream& ostr, toml::table&&)> toml_formatter = [](std::ostream& ostr, toml::table&& table) -> void { ostr << toml::toml_formatter{table}; };
		const static std::function<void(std::ostream& ostr, toml::table&&)> yaml_formatter = [](std::ostream& ostr, toml::table&& table) -> void { ostr << toml::yaml_formatter{table}; };
		const static std::function<void(std::ostream& ostr, toml::table&&)> json_formatter = [](std::ostream& ostr, toml::table&& table) -> void { ostr << toml::json_formatter{table}; };
		const static std::map<FileType, std::function<void(std::ostream& ofstr, toml::table&&)>> formatter_map = {
			{FileType::TOML, toml_formatter},
			{FileType::YAML, yaml_formatter},
			{FileType::YAML, yaml_formatter},
			{FileType::JSON, json_formatter},
		};

		auto dump_table = graph.dump(m_prod_line);
		if (!dump_table.has_value()) {
			SL_ERROR("Could not write schedule graph. Reason: {}", dump_table.error());
			return;
		}

		toml::table table = dump_table.value();

		auto it = formatter_map.find(file_type);
		if (it == formatter_map.end()) {
			SL_ERROR("'{}' file parser not available", file_type);
			return;
		} else {
			it->second(ostream, std::move(table));
		}
	}
	
} // namespace sl
