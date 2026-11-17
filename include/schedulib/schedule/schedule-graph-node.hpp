#pragma once

#include <any>
#include <expected>

#include "../util/macros.hpp"
#include "../util/error.hpp"
#include "../global.hpp"
#include "../job/job.hpp"


namespace sl::_internal
{
	class SGNode 
	{
	public:

		class JobData 
		{
		public:
			const time_t p { 0 }; // processing time (accounted for machine speed)
			const time_t setup { 0 }; // setup time (accounted for after gap)
			const time_t setup_start { 0 };
			const time_t start { 0 };
			const time_t finish { 0 };
			const time_t due_date { 0 };
			const double weight { 1.0 };

			JobData(const time_t real_proc_time, const time_t setup_time, const time_t setup_start, const time_t start, const time_t finish, const Job& job)
				: p(real_proc_time)
				, setup(setup_time)
				, setup_start(setup_start)
				, start(start)
				, finish(finish)
				, due_date(job.due_date())
				, weight(job.weight())
			{}
		};

		struct Position {
			index_t row { null_index };
			index_t col { null_index };

			friend bool operator==(Position left, Position right) {
				if (left.row == null_index || left.col == null_index) {
					left = {null_index, null_index};
				}
				if (right.row == null_index || right.col == null_index) {
					right = {null_index, null_index};
				}
				return left.row == right.row && left.col == right.col;
			}
		};

		constexpr inline static Position null_pos { null_index, null_index };

		class CriticalPath
		{
		private:
			time_t m_pre_start {std::numeric_limits<time_t>::min()};
			time_t m_pre_finish {std::numeric_limits<time_t>::min()};
			time_t m_post_start {std::numeric_limits<time_t>::max()};
			time_t m_post_finish {std::numeric_limits<time_t>::max()};
			bool m_is_critical { false };
			bool m_pass_complete { false };

		public:

			CriticalPath() = default;
			~CriticalPath() = default;

			void forward_pass(const time_t start, const time_t finish) {
				m_pre_start = start;
				m_pre_finish = finish;
			}

			bool backward_pass(const time_t finish) {
				if (m_pass_complete && finish >= m_post_finish) {
					return false;
				}
				m_post_finish = finish;
				m_post_start = m_pre_start + slack();
				m_is_critical = slack() <= 0; // can get negative
				const double tolerance = std::max(slack() / 1000.0, std::numeric_limits<double>::epsilon());
				SL_ASSERT(_internal::float_equal(m_post_finish - m_pre_finish, m_post_start - m_pre_start, tolerance), "{} != {}", m_post_finish - m_pre_finish, m_post_start - m_pre_start);
				m_pass_complete = true;
				return true;
			}

			void reset() {
				m_post_finish = {};
				m_post_start = {};
				m_is_critical = false;
				m_pass_complete = false;
			}

			time_t pre_start() const { return m_pre_start; }
			time_t post_start() const { return m_post_start; }
			time_t pre_finish() const { return m_pre_finish; }
			time_t post_finish() const { return m_post_start; }
			
			inline time_t slack() const { return m_post_finish - m_pre_finish; }
			inline bool is_critical() const { return m_is_critical; }
		};

	private:

		const index_t m_job_index {};
		const index_t m_stage_index {};
		const index_t m_stage_count {};
		const index_t m_machine_index { null_index };
		
		Position m_position;
		Position m_left_parent {};
		Position m_right_child {};
		size_t m_in_order_index {};
		
		JobData m_job_data;
		CriticalPath m_critical_path {};

		std::any m_user_data;

	public:

		SGNode(const index_t job_index, const index_t stage_index, const index_t machine_index, JobData&& job_data, Position&& predecessor, const index_t in_order_index, const size_t stage_count);
		~SGNode() = default;

		void set_successor(const Position& child) { m_right_child = child; }

		inline index_t job_index() const { return m_job_index; }
		inline index_t stage_index() const { return m_stage_index; }
		inline index_t machine_index() const { return m_machine_index; }

		inline const JobData& job() const { return m_job_data; }

		inline bool is_null() const { return m_position == null_pos; }
		inline Position position() const { return m_position; }
		inline Position left() const { return m_left_parent; }
		inline Position up() const { 
			if (stage_index() == 0 || stage_index() == null_index) {
				return null_pos;
			}
			return Position {
				.row = stage_index() - 1,
				.col = m_job_index,
			};
		}
		inline Position right() const { return m_right_child; }
		inline Position down() const {
			if (stage_index() + 1 >= m_stage_count || stage_index() == null_index) {
				return null_pos;
			}
			return Position {
				.row = stage_index() + 1,
				.col = m_job_index,
			};
		}
		inline index_t in_order_index() const { return m_in_order_index; }

		inline time_t makespan() const { return m_job_data.finish; }
		inline double tardiness() const { return m_job_data.weight * std::max(makespan() - m_job_data.due_date, 0.0); }

		inline void critical_path_forward(const time_t early_start, const time_t early_finish) {
			m_critical_path.forward_pass(early_start, early_finish);
		}
		inline bool critical_path_backward(const time_t late_finish) {
			return m_critical_path.backward_pass(late_finish);
		}
		void reset_critical_path() {
			m_critical_path.reset();
		}
		inline const CriticalPath& critical_path() const { return m_critical_path; }
		inline bool is_critical() const { return m_critical_path.is_critical(); }
		inline time_t slack() const { return m_critical_path.slack(); }

		template <typename T>
		void user_set(T&& val) { m_user_data = std::make_any<T>(std::forward<T>(val)); }
		template <typename T>
		auto user_get() const -> std::expected<T, Error> {
			try {
				return std::any_cast<T>(m_user_data);
			} catch (const std::bad_any_cast& e) {
				return std::unexpected(Error(ErrorCode::BAD_CAST, std::format("node user data is not of type '{}'", typeid(T).name())));
			}
		}
		void user_clear() { m_user_data.reset(); }

		friend bool operator==(const SGNode& left, const SGNode& right) {
			return left.m_job_index == right.m_job_index && left.m_stage_index == right.m_stage_index;
		}
	};
	
} // namespace sl::_internal
