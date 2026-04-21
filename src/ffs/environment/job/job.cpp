#include <ffs/environment/job/job.hpp>


namespace ffs
{
	
	Job::Job(const std::string_view name, const time_t release_date, const time_t due_date, const float weight)
		: name(name), release_date(release_date), due_date(due_date), weight(weight)
	{}

	Job::Job(const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const float weight)
		: name(name), release_date(release_date), due_date(due_date), m_tasks(std::move(tasks)), weight(weight)
	{}

	Job::Job(const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task>& tasks, const float weight)
		: name(name), release_date(release_date), due_date(due_date), m_tasks(tasks.begin(), tasks.end()), weight(weight)
	{}
	
	size_t Job::add_task(const time_t processing_time, const time_t setup_time)
	{
		const size_t stage = m_tasks.size();
		m_tasks.emplace_back(stage, processing_time, setup_time);
		return stage;
	}
	
} // namespace ffs
