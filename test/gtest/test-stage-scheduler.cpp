#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <schedulib/schedulib.hpp>
#include <schedulib/schedule/stage-scheduler.hpp>


class TestStageScheduler : public testing::Test
{
protected:

	const std::vector<sl::Stage> stages_0;
	const std::vector<sl::Stage> stages_1;
	const std::vector<sl::Stage> stages_2;
	const std::vector<sl::Stage> stages_empty;

	const sl::ProductionLine prod_line_0;
	const sl::ProductionLine prod_line_1;
	const sl::ProductionLine prod_line_2;

	const std::vector<sl::Job> jobs_0;
	const std::vector<sl::Job> jobs_1;
	const std::vector<sl::Job> jobs_2;
	const std::vector<sl::Job> jobs_empty;

	sl::_internal::StageScheduler stage_scheduler_0;
	sl::_internal::StageScheduler stage_scheduler_1;
	sl::_internal::StageScheduler stage_scheduler_2;
	sl::_internal::StageScheduler stage_scheduler_empty;


	TestStageScheduler()
		: stages_0({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 2.0)}) })
		, stages_1({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 1.0), sl::Machine("M1", 2.0)}) })
		, stages_2({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 2.0), sl::Machine("M1", 2.0)}) })
		, stages_empty({ sl::Stage("Stage empty", std::vector<sl::Machine>{}) })
		, prod_line_0(std::move(stages_0))
		, prod_line_1(std::move(stages_1))
		, prod_line_2(std::move(stages_2))
		, jobs_0(std::vector<sl::Job>{
			sl::Job(prod_line_0.stage_count(), "J0",  5, 0, std::vector<sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_0.stage_count(), "J1", 15, 0, std::vector<sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_0.stage_count(), "J2", 25, 0, std::vector<sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_0.stage_count(), "J3", 35, 0, std::vector<sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_0.stage_count(), "J4", 45, 0, std::vector<sl::Task>{sl::Task{0, 40, 40, 4}}),
		})
		, jobs_1(std::vector<sl::Job>{
			sl::Job(prod_line_1.stage_count(), "J0",  5, 0, std::vector<sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_1.stage_count(), "J1", 15, 0, std::vector<sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_1.stage_count(), "J2", 25, 0, std::vector<sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_1.stage_count(), "J3", 35, 0, std::vector<sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_1.stage_count(), "J4", 45, 0, std::vector<sl::Task>{sl::Task{0, 40, 40, 4}}),
		})
		, jobs_2(std::vector<sl::Job>{
			sl::Job(prod_line_2.stage_count(), "J0",  5, 0, std::vector<sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_2.stage_count(), "J1", 15, 0, std::vector<sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_2.stage_count(), "J2", 25, 0, std::vector<sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_2.stage_count(), "J3", 35, 0, std::vector<sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_2.stage_count(), "J4", 45, 0, std::vector<sl::Task>{sl::Task{0, 40, 40, 4}}),
		})
		, jobs_empty(std::vector<sl::Job>{
			sl::Job(prod_line_0.stage_count(), "JEmpty", 1, 1, std::vector<sl::Task>{sl::Task{1, 1, 1, 1}})
		})
		, stage_scheduler_0(stages_0[0], 0, jobs_0)
		, stage_scheduler_1(stages_1[0], 0, jobs_1)
		, stage_scheduler_2(stages_2[0], 0, jobs_2)
		, stage_scheduler_empty(stages_empty[0], 0, jobs_empty)
	{}
};


TEST_F(TestStageScheduler, TestStartsEmpty)
{
	EXPECT_EQ(stage_scheduler_0.current_time(), 0);
	EXPECT_EQ(stage_scheduler_0.last_scheduled(), sl::_internal::null_index);
	EXPECT_EQ(stage_scheduler_1.current_time(), 0);
	EXPECT_EQ(stage_scheduler_1.last_scheduled(), sl::_internal::null_index);
	EXPECT_EQ(stage_scheduler_2.current_time(), 0);
	EXPECT_EQ(stage_scheduler_2.last_scheduled(), sl::_internal::null_index);
	
	EXPECT_EQ(stage_scheduler_empty.current_time(), 0);
	EXPECT_EQ(stage_scheduler_empty.last_scheduled(), sl::_internal::null_index);
	EXPECT_EQ(stage_scheduler_0.next_available(), 0);
	EXPECT_EQ(stage_scheduler_1.next_available(), 0);
	EXPECT_EQ(stage_scheduler_2.next_available(), 0);
}


TEST_F(TestStageScheduler, TestSchedulesJobs)
{
	// subject to change as setup model changes
	// be aware of setup gaps
	// EXPECT_TRUE(stage_scheduler_0.schedule_job(0, jobs_0[0].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_0.current_time(), 5);
	// EXPECT_EQ(stage_scheduler_0.last_scheduled(), 0);
	// EXPECT_TRUE(stage_scheduler_0.schedule_job(1, jobs_0[1].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_0.current_time(), 20);
	// EXPECT_EQ(stage_scheduler_0.last_scheduled(), 1);
	// EXPECT_TRUE(stage_scheduler_0.schedule_job(2, jobs_0[2].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_0.current_time(), 50);
	// EXPECT_EQ(stage_scheduler_0.last_scheduled(), 2);
	// EXPECT_TRUE(stage_scheduler_0.schedule_job(3, jobs_0[3].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_0.current_time(), 95);
	// EXPECT_EQ(stage_scheduler_0.last_scheduled(), 3);
	// EXPECT_TRUE(stage_scheduler_0.schedule_job(4, jobs_0[4].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_0.current_time(), 155);
	// EXPECT_EQ(stage_scheduler_0.last_scheduled(), 4);

	// EXPECT_TRUE(stage_scheduler_1.schedule_job(0, jobs_1[0].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_1.current_time(), 0);
	// EXPECT_EQ(stage_scheduler_1.last_scheduled(), 0);
	// EXPECT_TRUE(stage_scheduler_1.schedule_job(1, jobs_1[1].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_1.current_time(), 5);
	// EXPECT_EQ(stage_scheduler_1.last_scheduled(), 1);
	// EXPECT_TRUE(stage_scheduler_1.schedule_job(2, jobs_1[2].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_1.current_time(), 20);
	// EXPECT_EQ(stage_scheduler_1.last_scheduled(), 2);
	// EXPECT_TRUE(stage_scheduler_1.schedule_job(3, jobs_1[3].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_1.current_time(), 45);
	// EXPECT_EQ(stage_scheduler_1.last_scheduled(), 3);
	// EXPECT_TRUE(stage_scheduler_1.schedule_job(4, jobs_1[4].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_1.current_time(), 45);
	// EXPECT_EQ(stage_scheduler_1.last_scheduled(), 4);

	// EXPECT_TRUE(stage_scheduler_2.schedule_job(0, jobs_2[0].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_2.current_time(), 0);
	// EXPECT_EQ(stage_scheduler_2.last_scheduled(), 0);
	// EXPECT_TRUE(stage_scheduler_2.schedule_job(1, jobs_2[1].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_2.current_time(), 5);
	// EXPECT_EQ(stage_scheduler_2.last_scheduled(), 1);
	// EXPECT_TRUE(stage_scheduler_2.schedule_job(2, jobs_2[2].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_2.current_time(), 20);
	// EXPECT_EQ(stage_scheduler_2.last_scheduled(), 2);
	// EXPECT_TRUE(stage_scheduler_2.schedule_job(3, jobs_2[3].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_2.current_time(), 35);
	// EXPECT_EQ(stage_scheduler_2.last_scheduled(), 3);
	// EXPECT_TRUE(stage_scheduler_2.schedule_job(4, jobs_2[4].release_date()).has_value());
	// EXPECT_EQ(stage_scheduler_2.current_time(), 65);
	// EXPECT_EQ(stage_scheduler_2.last_scheduled(), 4);

	// ASSERT_DEATH(stage_scheduler_empty.schedule_job(0, jobs_empty[0].release_date()).value(), testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_EQ(stage_scheduler_empty.current_time(), 0);
	EXPECT_EQ(stage_scheduler_empty.last_scheduled(), sl::_internal::null_index);
}

TEST_F(TestStageScheduler, TestReturnsMachineAndPredecessor)
{
	auto first = stage_scheduler_0.schedule_job(0, jobs_0[0].release_date());
	ASSERT_TRUE(first.has_value());
	EXPECT_EQ(first->machine, 0);
	EXPECT_EQ(first->predecessor, sl::_internal::null_index);

	auto second = stage_scheduler_0.schedule_job(1, jobs_0[1].release_date());
	ASSERT_TRUE(second.has_value());
	EXPECT_EQ(second->machine, 0);
	EXPECT_EQ(second->predecessor, 0);
}

TEST_F(TestStageScheduler, TestAcceptsJobPointers)
{
	std::vector<const sl::Job*> jobs;
	for (const sl::Job& job : jobs_0) {
		jobs.push_back(&job);
	}

	sl::_internal::StageScheduler scheduler(stages_0[0], 0, jobs);
	auto result = scheduler.schedule_job(0, jobs_0[0].release_date());
	ASSERT_TRUE(result.has_value());

	EXPECT_EQ(result->machine, 0);
	EXPECT_EQ(result->predecessor, sl::_internal::null_index);
	EXPECT_EQ(scheduler.current_time(), 5);
	EXPECT_EQ(scheduler.last_scheduled(), 0);
}