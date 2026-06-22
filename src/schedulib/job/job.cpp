#include <schedulib/job/job.hpp>

#include <schedulib/util/macros.hpp>


namespace sl
{
	
	Job::Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const float weight)
		: name(name)
		, release_date(release_date)
		, due_date(due_date)
		, weight(weight)
		, m_uuid(std::hash<std::string_view>{}(name))
		, m_stage_count(production_line.stage_count())
	{
		preload_tasks();
	}

	Job::Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const float weight)
		: name(name)
		, release_date(release_date)
		, due_date(due_date)
		, weight(weight)
		, m_uuid(std::hash<std::string_view>{}(name))
		, m_stage_count(production_line.stage_count())
		, m_tasks(std::move(tasks))
	{}

	Job::Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task>& tasks, const float weight)
		: name(name)
		, release_date(release_date)
		, due_date(due_date)
		, weight(weight)
		, m_uuid(std::hash<std::string_view>{}(name))
		, m_stage_count(production_line.stage_count())
		, m_tasks(tasks.begin(), tasks.end())
	{}
	

    bool Job::add_task(const size_t stage_index, const time_t processing_time, const time_t setup_time)
    {
		if (stage_index >= m_stage_count) {
			SL_ERROR("Job '{}': stage index out of bounds [0, {}) - got '{}'", name, m_stage_count, stage_index);
			return false;
		}

		m_tasks[stage_index] = Task(stage_index, processing_time, setup_time);
		return true;
	}
	

    const Task& Job::task(const size_t stage_index) const
    {
		SL_ASSERT(stage_index < m_stage_count);
		return m_tasks.at(stage_index);
	}


	time_t Job::setup_time(const Job& prev_job, const Job& this_job, const size_t stage_index)
	{
		if (prev_job.uuid() == this_job.uuid()) {
			return static_cast<time_t>(0);
		}

		// M.L.Pinedo model
		// return std::abs(this_job[stage_index].setup_time() - prev_job[stage_index].setup_time());

		// my model
		return this_job[stage_index].setup_time();
	}

	time_t Job::setup_time(const Job& this_job, const size_t stage_index)
	{
		// M.L.Pinedo model
		// return 0;

		// my model
		return this_job[stage_index].setup_time();
	}


    void Job::preload_tasks()
    {
		// initialize tasks with default processing_time=0
		m_tasks.reserve(m_stage_count);
		for (size_t i = 0; i < m_stage_count; i++) {
			m_tasks.emplace_back(i, 0, 0);
		}
	}

} // namespace sl
