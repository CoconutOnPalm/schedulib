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

		// job_buffer_pinedo.push("Job 0", 1, 30, 2)
		// 	.add_task(16, 4)
		// 	.add_task(16, 3)
		// 	.add_task(16, 2);
		// job_buffer_pinedo.push("Job 1", 5, 35, 2)
		// 	.add_task(24, 2)
		// 	.add_task(24, 4)
		// 	.add_task(24, 2);
		// job_buffer_pinedo.push("Job 2", 9, 60, 1)
		// 	.add_task(20, 3)
		// 	.add_task(20, 1)
		// 	.add_task(20, 4);
		// job_buffer_pinedo.push("Job 3", 7, 71, 2)
		// 	.add_task(32, 1)
		// 	.add_task(32, 3)
		// 	.add_task(32, 1);
		// job_buffer_pinedo.push("Job 4", 15, 27, 2)
		// 	.add_task(28, 4)
		// 	.add_task(28, 1)
		// 	.add_task(28, 2);
		// job_buffer_pinedo.push("Job 5", 6, 63, 1)
		// 	.add_task(22, 2)
		// 	.add_task(22, 3)
		// 	.add_task(22, 3);
	}
};