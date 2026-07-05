#include <schedulib/job/job-buffer.hpp>


namespace sl
{

	JobBuffer::JobBuffer(const sl::ProductionLine& production_line, const size_t predicted_job_count)
		: m_stage_count(production_line.stage_count())
	{
		m_jobs.reserve(predicted_job_count);
	}
	
} // namespace sl
