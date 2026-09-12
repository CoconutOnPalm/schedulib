#include <schedulib/job/task-buffer.hpp>

#include <schedulib/util/misc.hpp>

namespace sl
{
	TaskBuffer::TaskBuffer(const size_t stage_count)
		: m_stage_count(stage_count)
		, m_counter(0)
	{
		m_tasks.reserve(stage_count);
	}

	void TaskBuffer::add(const time_t processing_time, const time_t setup_time, const std::string_view family)
	{
		m_tasks.emplace_back(m_counter++, processing_time, setup_time, _internal::hash_task_family(family));
	}

    void TaskBuffer::add_empty()
    {
		add(0, 0, "");
    }

	
} // namespace sl
