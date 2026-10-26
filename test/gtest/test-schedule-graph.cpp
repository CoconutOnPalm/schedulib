#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <schedulib/schedulib.hpp>
#include <schedulib/schedule/schedule-graph.hpp>


class TestScheduleGraph : public testing::Test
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

	sl::_internal::ScheduleGraph graph_0;
	sl::_internal::ScheduleGraph graph_1;
	sl::_internal::ScheduleGraph graph_2;
	sl::_internal::ScheduleGraph graph_empty;


	TestScheduleGraph()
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
			sl::Job(prod_line_1.stage_count(), "J0", 5, 6, std::vector<sl::Task>{sl::Task{0, 4, 1, 0}}, 2), // machine speed not affecting p
		})
		, jobs_2(std::vector<sl::Job>{
			sl::Job(prod_line_2.stage_count(), "J0",  5, 0, std::vector<sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_2.stage_count(), "J1", 15, 0, std::vector<sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_2.stage_count(), "J2", 25, 0, std::vector<sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_2.stage_count(), "J3", 35, 0, std::vector<sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_2.stage_count(), "J4", 45, 0, std::vector<sl::Task>{sl::Task{0, 40, 40, 4}}),
		})
		, graph_0(stages_0.size(), jobs_0, std::vector<sl::index_t>{0, 1, 2, 3, 4})
		, graph_1(stages_1.size(), jobs_1, std::vector<sl::index_t>{0, 1, 2, 3, 4})
		, graph_2(stages_2.size(), jobs_2, std::vector<sl::index_t>{0, 1, 2, 3, 4})
		, graph_empty(0, jobs_empty, {})
	{

	}
};



TEST_F(TestScheduleGraph, TestEmpty)
{
	EXPECT_FLOAT_EQ(graph_empty.makespan(), 0.0);
	EXPECT_FLOAT_EQ(graph_empty.tardiness(), 0.0);
	EXPECT_FALSE(graph_empty.makespan_at(0, 0).has_value());
	EXPECT_FALSE(graph_empty.tardiness_at(0).has_value());

	// not valid in multithreaded context
	// EXPECT_DEATH({
	// 	const auto order = graph_empty.partial_order(1000);
	// 	EXPECT_TRUE(order.empty());
	// }, testing::HasSubstr("ASSERTION FAILED"));
}

TEST_F(TestScheduleGraph, TestAddsTask)
{
	auto result = graph_1.add_task(0, 0, sl::_internal::null_index, 1, jobs_1[0][0].processing_time());
	ASSERT_TRUE(result.has_value());
	EXPECT_FLOAT_EQ(*result, 9.0);

	auto makespan = graph_1.makespan_at(0, 0);
	ASSERT_TRUE(makespan.has_value());
	EXPECT_FLOAT_EQ(*makespan, 9.0);

	auto tardiness = graph_1.tardiness_at(0);
	ASSERT_TRUE(tardiness.has_value());
	EXPECT_FLOAT_EQ(*tardiness, 6.0);
	EXPECT_FLOAT_EQ(graph_1.makespan(), 9.0);
	EXPECT_FLOAT_EQ(graph_1.tardiness(), 6.0);
}

TEST_F(TestScheduleGraph, TestRejectsInvalidTask)
{
	auto result = graph_1.add_task(0, 0, sl::_internal::null_index, 1, jobs_1[0][0].processing_time());
	ASSERT_TRUE(result.has_value());

	EXPECT_FALSE(graph_1.add_task(1, 0, 0, 0, 0).has_value());
	EXPECT_FALSE(graph_1.add_task(0, 1, 0, 0, 0).has_value());
	EXPECT_FALSE(graph_1.add_task(0, 0, 1, 0, 0).has_value());

	auto makespan = graph_1.makespan_at(0, 0);
	ASSERT_TRUE(makespan.has_value());
	EXPECT_FLOAT_EQ(*makespan, 9.0);

	auto tardiness = graph_1.tardiness_at(0);
	ASSERT_TRUE(tardiness.has_value());
	EXPECT_FLOAT_EQ(*tardiness, 6.0);
}

TEST_F(TestScheduleGraph, TestRequiresPreviousStageTask)
{
	std::vector<sl::Job> jobs{
		sl::Job(2, "J0", 5, 20, std::vector<sl::Task>{sl::Task(0, 4, 0), sl::Task(1, 3, 0)})
	};
	std::vector<sl::index_t> order{0};
	sl::_internal::ScheduleGraph graph(2, jobs, order);

	// not valid in multithreaded context
	// EXPECT_DEATH(graph.partial_order(1000), testing::HasSubstr("ASSERTION FAILED"));

	auto first_stage = graph.add_task(0, 0, sl::_internal::null_index, 0, 4);
	ASSERT_TRUE(first_stage.has_value());
	EXPECT_FLOAT_EQ(*first_stage, 9.0);

	auto second_stage = graph.add_task(1, 0, sl::_internal::null_index, 0, 3);
	ASSERT_TRUE(second_stage.has_value());
	EXPECT_FLOAT_EQ(*second_stage, 12.0);
	EXPECT_FLOAT_EQ(graph.makespan(), 12.0);
}

TEST_F(TestScheduleGraph, TestPartialOrder)
{
	const std::vector<sl::index_t> expected{0, 1, 2, 3, 4};

	EXPECT_EQ(graph_0.partial_order(0), expected);
	// not valid in multithreaded context
	// EXPECT_DEATH(graph_empty.partial_order(1000), testing::HasSubstr("ASSERTION FAILED"));
}

TEST_F(TestScheduleGraph, TestNeighborhoodComplete)
{
	const std::vector<sl::_internal::NeighborhoodMove> expected{
		{{{0, 1}}}, {{{0, 2}}}, {{{0, 3}}}, {{{0, 4}}},
		{{{1, 2}}}, {{{1, 3}}}, {{{1, 4}}},
		{{{2, 3}}}, {{{2, 4}}},
		{{{3, 4}}}
	};

	EXPECT_EQ(graph_0.moves({}, sl::Neighborhood::Complete), expected);
	EXPECT_TRUE(graph_empty.moves({}, sl::Neighborhood::Complete).empty());
}

TEST_F(TestScheduleGraph, TestNeighborhoodAdjacent)
{
	const std::vector<sl::_internal::NeighborhoodMove> expected = { {{{0, 1}}}, {{{1, 2}}}, {{{2, 3}}}, {{{3, 4}}} };
	EXPECT_EQ(graph_0.moves({}, sl::Neighborhood::Adjacent), expected);
	EXPECT_TRUE(graph_empty.moves({}, sl::Neighborhood::Adjacent).empty());
}

TEST_F(TestScheduleGraph, TestClearsStages)
{
	auto result = graph_1.add_task(0, 0, sl::_internal::null_index, 1, jobs_1[0][0].processing_time());
	ASSERT_TRUE(result.has_value());

	const std::vector<sl::index_t> new_order{0};
	graph_1.clear_stages(0, new_order);

	EXPECT_FALSE(graph_1.makespan_at(0, 0).has_value());
	EXPECT_EQ(graph_1.partial_order(0), new_order);
	// not valid in multithreaded context
	// EXPECT_DEATH(graph_1.partial_order(1000), testing::HasSubstr("ASSERTION FAILED"));

	EXPECT_EQ(graph_1.partial_order(0), new_order);
}

TEST_F(TestScheduleGraph, TestRejectsEmptyGraphTask)
{
	EXPECT_FALSE(graph_empty.add_task(0, 0, sl::_internal::null_index, 0, 1).has_value());
	EXPECT_FALSE(graph_empty.makespan_at(0, 0).has_value());
	EXPECT_FALSE(graph_empty.tardiness_at(0).has_value());
	EXPECT_FLOAT_EQ(graph_empty.makespan(), 0.0);
	EXPECT_FLOAT_EQ(graph_empty.tardiness(), 0.0);
}
