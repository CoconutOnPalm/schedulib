#include <gtest/gtest.h>

#include <schedulib/schedulib.hpp>


class TestBPSS : public testing::Test
{
protected:

	sl::ProductionLine prod_line_pinedo;
	sl::JobBuffer job_buffer_pinedo;

	TestBPSS()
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

		job_buffer_pinedo.push("Job 0", 1, 30, 2)
			.add_task(16, 4)
			.add_task(16, 3)
			.add_task(16, 2);
		job_buffer_pinedo.push("Job 1", 5, 35, 2)
			.add_task(24, 2)
			.add_task(24, 4)
			.add_task(24, 2);
		job_buffer_pinedo.push("Job 2", 9, 60, 1)
			.add_task(20, 3)
			.add_task(20, 1)
			.add_task(20, 4);
		job_buffer_pinedo.push("Job 3", 7, 71, 2)
			.add_task(32, 1)
			.add_task(32, 3)
			.add_task(32, 1);
		job_buffer_pinedo.push("Job 4", 15, 27, 2)
			.add_task(28, 4)
			.add_task(28, 1)
			.add_task(28, 2);
		job_buffer_pinedo.push("Job 5", 6, 63, 1)
			.add_task(22, 2)
			.add_task(22, 3)
			.add_task(22, 3);
	}
};


TEST_F(TestBPSS, PinedoTest)
{
	sl::FlexibleFlowShop ffs(std::move(prod_line_pinedo), std::move(job_buffer_pinedo));
	ASSERT_EQ(ffs.job_count(), 6);
	ASSERT_EQ(ffs.stage_count(), 3);
	ASSERT_EQ(ffs.production_line().machine_count(), 4);
	sl::Schedule schedule = ffs.bpss(2.0f, 2.0f, 0.7f);
	EXPECT_LT(schedule.makespan(), 110.f); // currently 103.5f
	EXPECT_LT(schedule.tardiness(), 180.f); // currently 164.5f
}

TEST_F(TestBPSS, RepeatedTest)
{
	sl::FlexibleFlowShop ffs(std::move(prod_line_pinedo), std::move(job_buffer_pinedo));
	ASSERT_EQ(ffs.job_count(), 6);
	ASSERT_EQ(ffs.stage_count(), 3);
	ASSERT_EQ(ffs.production_line().machine_count(), 4);

	sl::Schedule schedule1 = ffs.bpss(2.0f, 2.0f, 0.7f);
	sl::Schedule schedule2 = ffs.bpss(2.0f, 2.0f, 0.7f);
	EXPECT_EQ(schedule1.makespan(), schedule2.makespan());
	EXPECT_EQ(schedule1.tardiness(), schedule2.tardiness());
}

TEST_F(TestBPSS, EmptyTest)
{
	sl::ProductionLine prod_line_empty;
	sl::JobBuffer job_buffer_empty(prod_line_empty.stage_count());
	sl::FlexibleFlowShop ffs(std::move(prod_line_empty), std::move(job_buffer_empty));
	ASSERT_EQ(ffs.job_count(), 0);
	ASSERT_EQ(ffs.stage_count(), 0);
	ASSERT_EQ(ffs.production_line().machine_count(), 0);
	sl::Schedule schedule = ffs.bpss(2.0f, 2.0f, 0.7f);
	EXPECT_EQ(schedule.makespan(), 0.f); // currently 103.5f
	EXPECT_EQ(schedule.tardiness(), 0.f); // currently 164.5f
}