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
			sl::Job(prod_line_0->stage_count(), "J0",  5, 0, std::span<const sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_0->stage_count(), "J1", 15, 0, std::span<const sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_0->stage_count(), "J2", 25, 0, std::span<const sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_0->stage_count(), "J3", 35, 0, std::span<const sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_0->stage_count(), "J4", 45, 0, std::span<const sl::Task>{sl::Task{0, 40, 40, 4}}),
		}))
		, jobs_empty(std::make_shared<const std::vector<sl::Job>>())
		, schedule_0(prod_line_0, jobs_0, std::vector<sl::index_t>{0, 2, 1, 4, 3})
		, schedule_empty(prod_line_empty, jobs_empty, std::vector<sl::index_t>{})
	{}
};


TEST_F(TestSchedule, SetupTest)
{
	// EXPECT_NO_FATAL_FAILURE(sl::ScheduleMock(nullptr, {}, std::span<const index_t>{1, 0, 3}));
	EXPECT_NO_FATAL_FAILURE(sl::ScheduleMock(prod_line_0, jobs_empty, std::vector<sl::index_t>{1, 0, 3}));
	EXPECT_NO_FATAL_FAILURE(sl::ScheduleMock(prod_line_0, jobs_0, std::vector<sl::index_t>{1, 0, 3, 7}));
}

TEST_F(TestSchedule, FuncTest)
{
	EXPECT_FLOAT_EQ(schedule_0.makespan(), 105);
	EXPECT_FLOAT_EQ(schedule_0.tardiness(), 255);

	EXPECT_FLOAT_EQ(schedule_empty.makespan(), 0);
	EXPECT_FLOAT_EQ(schedule_empty.tardiness(), 0);
}

TEST_F(TestSchedule, IOTest)
{
	// std::stringstream schedule_empty_ss;
	// ASSERT_NO_FATAL_FAILURE(schedule_empty.dump_to_stream(schedule_empty_ss, sl::FileType::YAML));
	// ASSERT_EQ(schedule_empty_ss.str(), "");
	// ASSERT_NO_FATAL_FAILURE(schedule_empty.dump_to_stream(schedule_empty_ss, sl::FileType::TOML));
	// ASSERT_EQ(schedule_empty_ss.str(), "");
	// ASSERT_NO_FATAL_FAILURE(schedule_empty.dump_to_stream(schedule_empty_ss, sl::FileType::JSON));
	// ASSERT_EQ(schedule_empty_ss.str(), "");
}