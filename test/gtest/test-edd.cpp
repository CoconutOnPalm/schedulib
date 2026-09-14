#include <gtest/gtest.h>
#include "test-algorithm.hpp"


class TestEDD : public TestAlgorithm {};

TEST_F(TestEDD, TestPinedo)
{
	sl::FlexibleFlowShop ffs(std::move(prod_line_pinedo), std::move(job_buffer_pinedo));
	ASSERT_EQ(ffs.job_count(), 6);
	ASSERT_EQ(ffs.stage_count(), 3);
	ASSERT_EQ(ffs.production_line().machine_count(), 4);
	sl::Schedule schedule = ffs.edd();
	EXPECT_LE(schedule.makespan(), 114.0f);
	EXPECT_LE(schedule.tardiness(), 372.5f);
}

TEST_F(TestEDD, TestRepeated)
{
	sl::FlexibleFlowShop ffs(std::move(prod_line_pinedo), std::move(job_buffer_pinedo));
	ASSERT_EQ(ffs.job_count(), 6);
	ASSERT_EQ(ffs.stage_count(), 3);
	ASSERT_EQ(ffs.production_line().machine_count(), 4);

	sl::Schedule schedule1 = ffs.edd();
	sl::Schedule schedule2 = ffs.edd();
	EXPECT_EQ(schedule1.makespan(), schedule2.makespan());
	EXPECT_EQ(schedule1.tardiness(), schedule2.tardiness());
}

TEST_F(TestEDD, TestEmpty)
{
	sl::ProductionLine prod_line_empty;
	sl::JobBuffer job_buffer_empty(prod_line_empty.stage_count());
	sl::FlexibleFlowShop ffs(std::move(prod_line_empty), std::move(job_buffer_empty));
	ASSERT_EQ(ffs.job_count(), 0);
	ASSERT_EQ(ffs.stage_count(), 0);
	ASSERT_EQ(ffs.production_line().machine_count(), 0);
	sl::Schedule schedule = ffs.edd();
	EXPECT_EQ(schedule.makespan(), 0.f);
	EXPECT_EQ(schedule.tardiness(), 0.f);
}