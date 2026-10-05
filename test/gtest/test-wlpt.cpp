#include <gtest/gtest.h>
#include "test-algorithm.hpp"


class TestWLPT : public TestAlgorithm {};

TEST_F(TestWLPT, TestPinedo)
{
	sl::FlexibleFlowShop ffs(std::move(prod_line_pinedo), std::move(job_buffer_pinedo));
	ASSERT_EQ(ffs.job_count(), 6);
	ASSERT_EQ(ffs.stage_count(), 3);
	ASSERT_EQ(ffs.production_line().machine_count(), 4);
	sl::Schedule schedule = ffs.wlpt();
	EXPECT_LE(schedule.makespan(), 112.5f);
	EXPECT_LE(schedule.tardiness(), 373.0f);
}

TEST_F(TestWLPT, TestRepeated)
{
	sl::FlexibleFlowShop ffs(std::move(prod_line_pinedo), std::move(job_buffer_pinedo));
	ASSERT_EQ(ffs.job_count(), 6);
	ASSERT_EQ(ffs.stage_count(), 3);
	ASSERT_EQ(ffs.production_line().machine_count(), 4);

	sl::Schedule schedule1 = ffs.wlpt();
	sl::Schedule schedule2 = ffs.wlpt();
	EXPECT_EQ(schedule1.makespan(), schedule2.makespan());
	EXPECT_EQ(schedule1.tardiness(), schedule2.tardiness());
}

TEST_F(TestWLPT, TestEmpty)
{
	sl::ProductionLine prod_line_empty;
	sl::JobBuffer job_buffer_empty(prod_line_empty.stage_count());
	sl::FlexibleFlowShop ffs(std::move(prod_line_empty), std::move(job_buffer_empty));
	ASSERT_EQ(ffs.job_count(), 0);
	ASSERT_EQ(ffs.stage_count(), 0);
	ASSERT_EQ(ffs.production_line().machine_count(), 0);
	sl::Schedule schedule = ffs.wlpt();
	EXPECT_EQ(schedule.makespan(), 0.0);
	EXPECT_EQ(schedule.tardiness(), 0.0);
}