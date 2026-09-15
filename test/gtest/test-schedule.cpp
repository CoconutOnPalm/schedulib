#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <schedulib/schedulib.hpp>


namespace sl
{

	class ScheduleMock : public Schedule
	{
	public:

		ScheduleMock(const sl::nnull_shared_ptr<const ProductionLine>& prod_line, const sl::nnull_shared_ptr<const std::vector<Job>> jobs, const std::span<const index_t> job_order)
			: Schedule(prod_line, jobs, job_order)
		{}
	};
	
} // namespace sl



class TestSchedule : public testing::Test
{
protected:

	const std::vector<sl::Stage> stages_0;
	const std::vector<sl::Stage> stages_empty;

	const sl::nnull_shared_ptr<const sl::ProductionLine> prod_line_0;
	const std::shared_ptr<const sl::ProductionLine> prod_line_empty {nullptr};
	
	const sl::nnull_shared_ptr<const std::vector<sl::Job>> jobs_0;
	const std::shared_ptr<const std::vector<sl::Job>> jobs_empty;

	sl::ScheduleMock schedule_0;
	sl::ScheduleMock schedule_empty;


	TestSchedule()
		: stages_0({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M1", 2.f), sl::Machine("M0", 1.f)}) })
		, stages_empty({ sl::Stage("Stage empty", std::vector<sl::Machine>{}) })
		, prod_line_0(std::make_unique<const sl::ProductionLine>(std::move(stages_0)))
		, prod_line_empty(std::make_unique<const sl::ProductionLine>())
		, jobs_0(std::make_shared<const std::vector<sl::Job>>(std::vector<sl::Job>{
			sl::Job(prod_line_0->stage_count(), "J0",  5, 0, std::vector<sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_0->stage_count(), "J1", 15, 0, std::vector<sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_0->stage_count(), "J2", 25, 0, std::vector<sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_0->stage_count(), "J3", 35, 0, std::vector<sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_0->stage_count(), "J4", 45, 0, std::vector<sl::Task>{sl::Task{0, 40, 40, 4}}),
		}))
		, jobs_empty(std::make_shared<const std::vector<sl::Job>>())
		, schedule_0(prod_line_0, jobs_0, std::vector<sl::index_t>{0, 2, 1, 4, 3})
		, schedule_empty(prod_line_empty, jobs_empty, std::vector<sl::index_t>{})
	{}
};


TEST_F(TestSchedule, TestConstructs)
{
	// EXPECT_NO_FATAL_FAILURE(sl::ScheduleMock(nullptr, {}, std::span<const index_t>{1, 0, 3}));
	EXPECT_NO_FATAL_FAILURE(sl::ScheduleMock(prod_line_0, jobs_empty, std::vector<sl::index_t>{1, 0, 3}));
	EXPECT_NO_FATAL_FAILURE(sl::ScheduleMock(prod_line_0, jobs_0, std::vector<sl::index_t>{1, 0, 3, 7}));

	const sl::ScheduleMock empty_schedule(prod_line_empty, jobs_empty, std::vector<sl::index_t>{});
	EXPECT_TRUE(empty_schedule.order().empty());
	EXPECT_EQ(empty_schedule.makespan(), 0);
	EXPECT_EQ(empty_schedule.tardiness(), 0);
}

TEST_F(TestSchedule, TestCalculates)
{
	EXPECT_FLOAT_EQ(schedule_0.makespan(), 105);
	EXPECT_FLOAT_EQ(schedule_0.tardiness(), 255);

	EXPECT_FLOAT_EQ(schedule_empty.makespan(), 0);
	EXPECT_FLOAT_EQ(schedule_empty.tardiness(), 0);
}

TEST_F(TestSchedule, TestOrdersJobs)
{
	// kinda don't have time for proper unit tests, but it is what it is 
	const std::vector<sl::Job> order = schedule_0.order();
	ASSERT_EQ(order.size(), 5);

	EXPECT_EQ(order[0].name(), "J0");
	EXPECT_EQ(order[1].name(), "J2");
	EXPECT_EQ(order[2].name(), "J1");
	EXPECT_EQ(order[3].name(), "J4");
	EXPECT_EQ(order[4].name(), "J3");
	EXPECT_TRUE(schedule_empty.order().empty());
}

TEST_F(TestSchedule, TestCopies)
{
	sl::Schedule copy(schedule_0);

	EXPECT_EQ(copy.makespan(), schedule_0.makespan());
	EXPECT_EQ(copy.tardiness(), schedule_0.tardiness());

	const std::vector<sl::Job> order = copy.order();
	ASSERT_EQ(order.size(), 5);
	EXPECT_EQ(order[0].name(), "J0");
	EXPECT_EQ(order[1].name(), "J2");
	EXPECT_EQ(order[2].name(), "J1");
	EXPECT_EQ(order[3].name(), "J4");
	EXPECT_EQ(order[4].name(), "J3");

	sl::Schedule empty_copy(schedule_empty);
	EXPECT_EQ(empty_copy.makespan(), 0);
	EXPECT_EQ(empty_copy.tardiness(), 0);
	EXPECT_TRUE(empty_copy.order().empty());
}

TEST_F(TestSchedule, TestCachesResults)
{
	EXPECT_EQ(schedule_0.makespan(), schedule_0.makespan());
	EXPECT_EQ(schedule_0.tardiness(), schedule_0.tardiness());
}
