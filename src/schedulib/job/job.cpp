#include <schedulib/job/job.hpp>

#include <schedulib/util/macros.hpp>
#include <schedulib/util/misc.hpp>


namespace sl
{
	
	Job::Job(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, const double weight)
		: m_name(name)
		, m_release_date(release_date)
		, m_due_date(due_date)
		, m_weight(weight)
		, m_stage_count(stage_count)
	{
		preload_tasks();
		calculate_total_p();
	}

	Job::Job(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, std::vector<Task>&& tasks, const double weight)
		: m_name(name)
		, m_release_date(release_date)
		, m_due_date(due_date)
		, m_weight(weight)
		, m_stage_count(stage_count)
		, m_tasks(std::move(tasks)) {
		calculate_total_p();
	}

	Job::Job(const size_t stage_count, const std::string_view name, const time_t release_date, const time_t due_date, const std::span<const Task> tasks, const double weight)
		: m_name(name)
		, m_release_date(release_date)
		, m_due_date(due_date)
		, m_weight(weight)
		, m_stage_count(stage_count)
		, m_tasks(tasks.begin(), tasks.end()) {
		calculate_total_p();
	}
	

    Job& Job::add_task(const index_t stage_index, const time_t processing_time, const time_t setup_time, const std::string_view family)
    {
		if (stage_index >= m_stage_count) {
			SL_ERROR("Job '{}': stage index out of bounds [0, {}) - got '{}'", this->name(), m_stage_count, stage_index);
			return *this;
		}

		const uint64_t family_uuid = _internal::hash_task_family(family);
		m_tasks[stage_index] = Task(stage_index, processing_time, setup_time, family_uuid);
		m_total_p += processing_time;
		return *this;
	}
	
    Job& Job::add_task(const time_t processing_time, const time_t setup_time, const std::string_view family)
    {
		if (m_current_stage_index >= m_stage_count) {
			SL_ERROR("Job '{}': adding task on stage index outside of bounds [0, {})", this->name(), m_stage_count);
			return *this;
		}

		return add_task(m_current_stage_index++, processing_time, setup_time, family);
	}


    const Task& Job::task_at(const index_t stage_index) const
    {
		SL_ASSERT(stage_index < m_stage_count);
		return m_tasks.at(stage_index);
	}


	time_t Job::setup_time(const Job& prev_job, const Job& this_job, const index_t stage_index)
	{
		SL_RECOVERABLE_ASSERT(stage_index < prev_job.available_stages(), 0, "stage [{}] out of bounds (0,{}]", stage_index, prev_job.available_stages());
		SL_RECOVERABLE_ASSERT(stage_index < this_job.available_stages(), 0, "stage [{}] out of bounds (0,{}]", stage_index, this_job.available_stages());

		const Task& prev_task = prev_job[stage_index];
		const Task& this_task = this_job[stage_index];

		if (this_job[stage_index].processing_time() == 0.0) {
			return 0.0;
		}

		const time_t prev_s = prev_task.setup_time();
		const time_t this_s = this_task.setup_time();

		const auto* this_policy = this_task.setup_policy();

		// check if prev and this jobs are the same jobs or their tasks are from the same family
		if (prev_task.family_uuid() == _internal::null_index && this_task.family_uuid() == _internal::null_index) {
			if (prev_job.name() == this_job.name()) /* same name = same job = same family */ {
				return this_policy->on_same_family(prev_s, this_s);
			} else {
				return this_policy->on_default(prev_s, this_s);
			}
		}
		if (prev_task.family_uuid() == this_task.family_uuid()) {
			return this_policy->on_same_family(prev_s, this_s);
		} else {
			return this_policy->on_default(prev_s, this_s);
		}
	}

	time_t Job::setup_time(const Job& this_job, const index_t stage_index)
	{
		SL_RECOVERABLE_ASSERT(stage_index < this_job.available_stages(), 0, "stage [{}] out of bounds (0,{}]", stage_index, this_job.available_stages());
		if (this_job[stage_index].processing_time() == 0.0) {
			return 0.0;
		}
		return this_job[stage_index].setup_policy()->on_first(this_job[stage_index].setup_time());
	}


    void Job::preload_tasks()
    {
		// initialize tasks with default processing_time=0
		m_tasks.reserve(m_stage_count);
		for (size_t i = 0; i < m_stage_count; i++) {
			m_tasks.emplace_back(i, 0, 0);
		}
	}

    void Job::calculate_total_p() {
		m_total_p = std::ranges::fold_left(m_tasks | std::views::transform(&Task::processing_time), 0.0, std::plus<double>{});
    }

} // namespace sl
