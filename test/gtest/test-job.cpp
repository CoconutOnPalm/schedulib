#include <gtest/gtest.h>

#include <schedulib/job/job.hpp>


TEST(TestJob, TestStartsWithDefaultTasks)
{
	sl::Job job(2, "job", 1, 30, 2.f);

	EXPECT_EQ(job.name(), "job");
	EXPECT_EQ(job.release_date(), 1);
	EXPECT_EQ(job.due_date(), 30);
	EXPECT_FLOAT_EQ(job.weight(), 2.f);
	ASSERT_EQ(job.tasks().size(), 2);
	EXPECT_EQ(job[0], sl::Task(0, 0, 0));
	EXPECT_EQ(job[1], sl::Task(1, 0, 0));
}

TEST(TestJob, TestZeroStagesHasNoTasks)
{
	sl::Job job(0, "empty", 0, 0);

	EXPECT_EQ(job.available_stages(), 0);
	EXPECT_TRUE(job.tasks().empty());
	EXPECT_EQ(&job.add_task(0, 10, 20), &job);
	EXPECT_TRUE(job.tasks().empty());
}

TEST(TestJob, TestAddsTasksByIndex)
{
	sl::Job job(2, "job", 0, 10);

	EXPECT_EQ(&job.add_task(1, 20, 3, "family"), &job);
	EXPECT_EQ(job[0], sl::Task(0, 0, 0));
	EXPECT_EQ(job[1].stage_index(), 1);
	EXPECT_EQ(job[1].processing_time(), 20);
	EXPECT_EQ(job[1].setup_time(), 3);
	EXPECT_NE(job[1].family_uuid(), sl::_internal::null_index);

	const sl::Task task = job[1];
	EXPECT_EQ(&job.add_task(2, 30, 4), &job);
	EXPECT_EQ(job[1], task);
}

TEST(TestJob, TestAddsTasksInOrder)
{
	sl::Job job(2, "job", 0, 10);

	job.add_task(10, 1).add_task(20, 2);
	const auto tasks = job.tasks();

	EXPECT_EQ(tasks[0], sl::Task(0, 10, 1));
	EXPECT_EQ(tasks[1], sl::Task(1, 20, 2));
	EXPECT_EQ(&job.add_task(30, 3), &job);
	EXPECT_EQ(job.tasks(), tasks);
}

TEST(TestJob, TestConstructsWithTasks)
{
	std::vector<sl::Task> tasks{
		sl::Task(0, 10, 1),
		sl::Task(1, 20, 2)
	};
	sl::Job job(2, "job", 4, 50, std::move(tasks), 2.5f);

	EXPECT_EQ(job.tasks().size(), 2);
	EXPECT_EQ(job[0], sl::Task(0, 10, 1));
	EXPECT_EQ(job[1], sl::Task(1, 20, 2));
}

TEST(TestJob, TestCalculatesDefaultSetupTime)
{
	sl::Job previous(1, "previous", 0, 10);
	sl::Job current(1, "current", 0, 10);
	previous.add_task(5, 2, "family A");
	current.add_task(7, 3, "family B");

	EXPECT_EQ(sl::Job::setup_time(current, 0), 0);
	EXPECT_EQ(sl::Job::setup_time(previous, current, 0), 3);

	previous.add_task(5, 2, "family A");
	current.add_task(7, 3, "family A");
	EXPECT_EQ(sl::Job::setup_time(previous, current, 1), 0);
}

TEST(TestJob, TestFormats)
{
	sl::Job job(0, "job", 1, 30, 2.f);

	EXPECT_EQ(std::format("{}", job), "Job{name='job', r=1, d=30, w=2}");
}
