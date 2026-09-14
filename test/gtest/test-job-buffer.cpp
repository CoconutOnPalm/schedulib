#include <gtest/gtest.h>
#include <schedulib/job/job-buffer.hpp>


TEST(TestJobBuffer, TestStartsEmpty)
{
	sl::JobBuffer buffer(3, 2);

	ASSERT_NE(buffer.jobs(), nullptr);
	EXPECT_TRUE(buffer.jobs()->empty());
}

TEST(TestJobBuffer, TestZeroStage)
{
	sl::JobBuffer buffer(0);

	EXPECT_NO_THROW(buffer.push("empty", 0, 0, {}));
	ASSERT_EQ(buffer.jobs()->size(), 1);
	EXPECT_EQ(buffer.jobs()->front().name(), "empty");
	EXPECT_EQ(buffer.jobs()->front().available_stages(), 0);
	EXPECT_TRUE(buffer.jobs()->front().tasks().empty());
}

TEST(TestJobBuffer, TestPushPreservesData)
{
	sl::JobBuffer buffer(3);
	std::vector<sl::Task> tasks{
		sl::Task(0, 10, 1, 101),
		sl::Task(1, 20, 2, 202),
		sl::Task(2, 30, 3, 303)
	};

	sl::Job& pushed_job = buffer.push("job", 4, 50, std::move(tasks), 2.5f);

	ASSERT_EQ(buffer.jobs()->size(), 1);
	EXPECT_EQ(&pushed_job, &buffer.jobs()->front());
	EXPECT_EQ(pushed_job.name(), "job");
	EXPECT_EQ(pushed_job.release_date(), 4);
	EXPECT_EQ(pushed_job.due_date(), 50);
	EXPECT_FLOAT_EQ(pushed_job.weight(), 2.5f);
	ASSERT_EQ(pushed_job.tasks().size(), 3);
	EXPECT_EQ(pushed_job[0], sl::Task(0, 10, 1, 101));
	EXPECT_EQ(pushed_job[1], sl::Task(1, 20, 2, 202));
	EXPECT_EQ(pushed_job[2], sl::Task(2, 30, 3, 303));
}

TEST(TestJobBuffer, TestCopySharesJobs)
{
	sl::JobBuffer original(1);
	sl::JobBuffer copy(original);

	original.push("job", 1, 2, {sl::Task(0, 3, 4)});

	ASSERT_EQ(original.jobs(), copy.jobs());
	ASSERT_EQ(copy.jobs()->size(), 1);
	EXPECT_EQ(copy.jobs()->front().name(), "job");
}