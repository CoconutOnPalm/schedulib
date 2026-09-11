#include <schedulib/job/job-buffer.hpp>


namespace sl
{

	JobBuffer::JobBuffer(const size_t stage_count, const size_t predicted_job_count)
		: m_stage_count(stage_count)
		, m_jobs(std::make_shared<std::vector<Job>>())
	{
		if (stage_count == 0) {
			SL_WARNING("stage_count=0 (passing from an uninitialized production line?)");
		}
		m_jobs->reserve(predicted_job_count);
	}
	
} // namespace sl
