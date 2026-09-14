#include <gtest/gtest.h>

#include <schedulib/job/task.hpp>


TEST(TestTask, TestCompares)
{
	sl::Task task(0, 20, 10);
	sl::Task same_task(task);
	sl::Task family_task(0, 20, 10, 1234567890);

	EXPECT_EQ(task.stage_index(), 0);
	EXPECT_EQ(task.setup_time(), 10);
	EXPECT_EQ(task.processing_time(), 20);
	EXPECT_EQ(task.family_uuid(), sl::_internal::null_index);
	EXPECT_EQ(task, same_task);
	EXPECT_NE(task, family_task);
}

TEST(TestTask, TestAssigns)
{
	sl::Task source(1, 30, 4, 1234567890);
	sl::Task target(0, 1, 2);

	target = source;

	EXPECT_EQ(target, source);
}

TEST(TestTask, TestUsesSetupPolicies)
{
	sl::Task task(0, 20, 10);

	ASSERT_NE(task.setup_policy(), nullptr);
	EXPECT_EQ(task.setup_policy()->on_default(3, 10), 10);
	EXPECT_EQ(task.setup_policy()->on_same_family(3, 10), 0);
	EXPECT_EQ(task.setup_policy()->on_first(10), 0);

	EXPECT_EQ(&task.set_setup_policy<sl::setup_policy::Pinedo>(), &task);
	EXPECT_EQ(task.setup_policy()->on_default(3, 10), 7);
	EXPECT_EQ(task.setup_policy()->on_same_family(3, 10), 0);
	EXPECT_EQ(task.setup_policy()->on_first(10), 0);
}

TEST(TestTask, TestFormats)
{
	sl::Task task(0, 20, 10);
	sl::Task family_task(1, 10, 10, 1234567890);

	EXPECT_EQ(std::format("{}", task), "Task{stage=0, s=10, p=20, f=null}");
	EXPECT_EQ(std::format("{}", family_task), "Task{stage=1, s=10, p=10, f=1234567890}");
}