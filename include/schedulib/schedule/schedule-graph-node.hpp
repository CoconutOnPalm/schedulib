#pragma once


#include "../util/macros.hpp"
#include "../global.hpp"


namespace sl::_internal
{
	class SGNode 
	{
	public:

		struct JobData {
			time_t p { 0 }; // processing time (accounted for machine speed)
			time_t setup { 0 }; // setup time (accounted for after gap)
			time_t setup_start { 0 };
			time_t start { 0 };
			time_t finish { 0 };
		};

		struct Position {
			index_t row { null_index };
			index_t col { null_index };
		};
		
	private:

		class CriticalPath
		{
		private:
			// pre-start/finish taken from JobData
			time_t m_pre_start {};
			time_t m_pre_finish {};
			time_t m_post_start {};
			time_t m_post_finish {};
			bool m_is_critical { false };

		public:

			CriticalPath() = default;
			~CriticalPath() = default;

			void forward_pass(const time_t start, const time_t finish) {
				m_pre_start = start;
				m_pre_finish = finish;
			}

			void backward_pass(const time_t start, const time_t finish) {
				m_post_start = start;
				m_post_finish = finish;
				m_is_critical = SL_FLOAT_EQ(slack(), 0);
				SL_ASSERT(SL_FLOAT_EQ(m_post_finish - m_pre_finish, m_post_start - m_pre_start));
			}
			
			inline time_t slack() const { return m_post_finish - m_pre_finish; }
			inline bool is_critical() const { return m_is_critical; }
		};

		const index_t m_job_index {};
		const index_t m_stage_index {};
		const index_t m_max_stage {};
		index_t m_machine_index { null_index };
		
		Position m_left_dependency { null_index };
		// index_t m_upper_dependency { null_index };

		Position m_right_child { null_index };
		// index_t m_lower_child { null_index };
		
		JobData m_job_data;
		CriticalPath m_critical_path;

	public:

		SGNode(const index_t job_index, const index_t stage_index, const index_t machine_index, const JobData& job_data, const Position& predecessor);
		~SGNode() = default;

		inline index_t job_index() const { return m_job_index; }
		inline index_t stage_index() const { return m_stage_index; }
		inline index_t machine_index() const { return m_machine_index; }
		inline Position left() const { return m_left_dependency; }
		inline Position up() const { 
			return Position{
				.row = stage_index() > 0 && stage_index() != null_index ? stage_index() - 1 : null_index,
				.col = m_job_index,
			};
		}
		inline Position right() const { return m_right_child; }
		inline Position down() const {
			return Position {
				.row = stage_index() < m_max_stage && stage_index() != null_index ? stage_index() + 1 : null_index,
				.col = m_job_index,
			};
		}

		inline time_t makespan() const { return m_job_data.finish; }

	};
	
} // namespace sl::_internal
