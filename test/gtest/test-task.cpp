#include <gtest/gtest.h>

#include <schedulib/job/task.hpp>


class TestTask : public testing::Test
{
protected:

	sl::Task t_task_0;
	sl::Task t_task_0_a;
	sl::Task t_task_0_b;
	sl::Task t_task_fam;

	TestTask()
		: t_task_0(0, 20, 10)
		, t_task_0_a(t_task_0)
		, t_task_0_b(0, 20, 10, 1234567890)
		, t_task_fam(1, 10, 10, 1234567890)
	{}
};


TEST_F(TestTask, SetupTest)
{
	ASSERT_EQ(t_task_0.stage_index(), 0);
	ASSERT_EQ(t_task_0.setup_time(), 10);
	ASSERT_EQ(t_task_0.processing_time(), 20);
	ASSERT_EQ(t_task_0.family_uuid(), sl::_internal::null_index);

	EXPECT_EQ(t_task_0, t_task_0_a);
	EXPECT_NE(t_task_0_a, t_task_0_b);

	ASSERT_EQ(t_task_fam.family_uuid(), 1234567890);
}


TEST_F(TestTask, FormatTest)
{
	EXPECT_EQ(std::format("{}", t_task_0), "Task{stage=0, s=10, p=20, f=null}");
	EXPECT_EQ(std::format("{}", t_task_fam), "Task{stage=1, s=10, p=10, f=1234567890}");
}