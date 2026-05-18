#include <ffs/job/job.hpp>

#include <ffs/util/macros.hpp>


namespace ffs
{
	
	Job::Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const float weight)
		: m_stage_count(production_line.stage_count())
		, name(name)
		, release_date(release_date)
		, due_date(due_date)
		, weight(weight)
	{
		preload_tasks();
	}

	Job::Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const float weight)
		: m_stage_count(production_line.stage_count())
		, name(name)
		, release_date(release_date)
		, due_date(due_date)
		, m_tasks(std::move(tasks))
		, weight(weight)
	{
		preload_tasks();
	}

	Job::Job(const ProductionLine& production_line, const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task>& tasks, const float weight)
		: m_stage_count(production_line.stage_count())
		, name(name)
		, release_date(release_date)
		, due_date(due_date)
		, m_tasks(tasks.begin(), tasks.end())
		, weight(weight)
	{
		preload_tasks();
	}
	

    bool Job::add_task(const size_t stage_index, const time_t processing_time)
    {
		if (stage_index >= m_stage_count) [[unlikely]] {
			FFS_ERROR("Job '{}': stage index out of bounds [0, {}] - got '{}'", name, m_stage_count, stage_index);
			return false;
		}

		m_tasks[stage_index].processing_time = processing_time;
		return true;
	}
	

    void Job::preload_tasks()
    {
		// initialize tasks with default processing_time=0
		m_tasks.reserve(m_stage_count);
		for (size_t i = 0; i < m_stage_count; i++) {
			m_tasks.emplace_back(i, 0);
		}
	}

} // namespace ffs
