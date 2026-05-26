#pragma once

#include "../global.hpp"


namespace sl
{
	
	class Task
	{
	private:
	
		size_t m_stage_index {};		// const
		time_t m_setup_time {};			// const
		time_t m_processing_time {};	// const
		
	public:

		Task(const size_t stage_index, const time_t processing_time, const time_t setup_time)
			: m_stage_index(stage_index), m_setup_time(setup_time), m_processing_time(processing_time)
		{}
		Task(const Task&) = default;
		Task(Task&&) = default;
		~Task() = default;

		Task& operator=(const Task& other) { m_stage_index = other.m_stage_index, m_setup_time = other.m_setup_time, m_processing_time = other.m_processing_time; return *this; }
	
		inline size_t stage_index() const { return m_stage_index; }
		inline time_t setup_time() const { return m_setup_time; }
		inline time_t processing_time() const { return m_processing_time; }
		

		friend bool operator==(const Task& left, const Task& right) { return left.m_stage_index == right.m_stage_index && left.m_setup_time == right.m_setup_time && left.m_processing_time == right.m_processing_time; }
	};
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::Task, char_T> : std::formatter<std::string>
{
	auto format(const sl::Task& task, std::format_context& ctx) const
	{
		return std::formatter<std::string>::format(std::format("Task{{stage={}, s={}, p={}}}", task.stage_index(), task.setup_time(), task.processing_time()), ctx);
	}
};