#pragma once

#include <unordered_map>

#include "../production-line/production-line.hpp"


namespace ffs
{

	class Schedule
	{
	public:

		struct ProcessingBlock
		{
			const time_t start_time;
			const time_t processing_time;
			const time_t finish_time;
		};

		struct MachineSchedule
		{
			const std::string job_name;
			const std::string stage_name;
			std::vector<ProcessingBlock> tasks;
		};

	private:

		std::unordered_map<std::string, MachineSchedule> m_schedule;

	public:

		Schedule() = default;
		Schedule(const ProductionLine& prod_line);
		~Schedule() = default;


	};
	
} // namespace ffs
