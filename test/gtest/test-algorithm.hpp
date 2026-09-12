#pragma once

#include <gtest/gtest.h>
#include <schedulib/schedulib.hpp>


class TestAlgorithm : public testing::Test
{
protected:

	sl::ProductionLine prod_line_pinedo;
	sl::JobBuffer job_buffer_pinedo;

	TestAlgorithm()
		: prod_line_pinedo()
		, job_buffer_pinedo(3)
	{
		prod_line_pinedo.add_stage("Stage 0")
			.add_machine("Machine 0", 4.f);
		prod_line_pinedo.add_stage("Stage 1")
			.add_machine("Machine 0", 1.f)
			.add_machine("Machine 1", 1.f);
		prod_line_pinedo.add_stage("Stage 2")
			.add_machine("Machine 0", 4.f);

		std::vector<std::vector<sl::Task>> tasks = {
			{{0, 16, 4}, {1, 16, 3}, {2, 16, 2}},
			{{0, 24, 2}, {1, 24, 4}, {2, 24, 2}},
			{{0, 20, 3}, {1, 20, 1}, {2, 20, 4}},
			{{0, 32, 1}, {1, 32, 3}, {2, 32, 1}},
			{{0, 28, 4}, {1, 28, 1}, {2, 28, 2}},
			{{0, 22, 2}, {1, 22, 3}, {2, 22, 3}},
		};
		job_buffer_pinedo.push("Job 0", 1, 30, std::move(tasks[0]), 2);
		job_buffer_pinedo.push("Job 1", 5, 35, std::move(tasks[1]), 2);
		job_buffer_pinedo.push("Job 2", 9, 60, std::move(tasks[2]), 1);
		job_buffer_pinedo.push("Job 3", 7, 71, std::move(tasks[3]), 2);
		job_buffer_pinedo.push("Job 4", 15, 27, std::move(tasks[4]), 2);
		job_buffer_pinedo.push("Job 5", 6, 63, std::move(tasks[5]), 1);
	}
};