#pragma once

#include <memory>

#include "setup-policy.hpp"
#include "../util/macros.hpp"


namespace sl
{
	
	class Task
	{
	private:
	
		time_t m_setup_time {};			// const
		time_t m_processing_time {};	// const
		index_t m_stage_index {};		// const
		uint64_t m_family_uuid {_internal::null_index};		// const

		std::unique_ptr<setup_policy::SetupPolicyBase> m_setup_policy;
		
	public:

		Task(const index_t stage_index, const time_t processing_time, const time_t setup_time, const uint64_t family_uuid = _internal::null_index)
			: m_setup_time(setup_time)
			, m_processing_time(processing_time)
			, m_stage_index(stage_index)
			, m_family_uuid{family_uuid}
			, m_setup_policy(std::make_unique<setup_policy::Default>())
		{}
		Task(const Task& other)
			: m_setup_time(other.m_setup_time)
			, m_processing_time(other.m_processing_time)
			, m_stage_index(other.m_stage_index)
			, m_family_uuid(other.m_family_uuid)
			, m_setup_policy(other.m_setup_policy->clone())
		{}
		Task(Task&&) = default;
		~Task() = default;

		Task& operator=(const Task& other) 
		{
			if (this == &other) { return *this; }
			m_setup_time = other.m_setup_time; 
			m_processing_time = other.m_processing_time; 
			m_stage_index = other.m_stage_index; 
			m_family_uuid = other.m_family_uuid;
			m_setup_policy = other.m_setup_policy->clone();
			return *this; 
		}
	
		inline index_t stage_index() const { return m_stage_index; }
		inline time_t setup_time() const { return m_setup_time; }
		inline time_t processing_time() const { return m_processing_time; }
		inline uint64_t family_uuid() const { return m_family_uuid; }

		template <typename SetupPolicy_T> requires setup_policy::IsSetupPolicy<SetupPolicy_T>
		Task& set_setup_policy()
		{
			m_setup_policy = std::make_unique<SetupPolicy_T>();
			return *this; // make into builder
		}

		setup_policy::SetupPolicyBase* setup_policy() const
		{
			SL_ASSERT(m_setup_policy);
			return m_setup_policy.get();
		}

		friend bool operator==(const Task& left, const Task& right) 
		{ 
			return (
				left.m_stage_index == right.m_stage_index && 
				left.m_setup_time == right.m_setup_time && 
				left.m_processing_time == right.m_processing_time &&
				left.m_family_uuid == right.m_family_uuid
			);
		}
	};
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::Task, char_T> : std::formatter<std::string>
{
	auto format(const sl::Task& task, std::format_context& ctx) const
	{
		const std::string family = (task.family_uuid() == sl::_internal::null_index) ? "null" : std::to_string(task.family_uuid());
		return std::formatter<std::string>::format(std::format("Task{{stage={}, s={}, p={}, f={}}}", task.stage_index(), task.setup_time(), task.processing_time(), family), ctx);
	}
};