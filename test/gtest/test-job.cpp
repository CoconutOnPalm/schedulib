#include <gtest/gtest.h>

#include <schedulib/schedulib.hpp>


class TestJob : public testing::Test
{
protected:

	const std::vector<sl::Stage> stages;

	sl::ProductionLine prod_line_0;
	sl::ProductionLine prod_line_empty;

	sl::Job t_j0;
	sl::Job t_j_empty;

	TestJob()
		: stages({
			sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 4.f)}),
			sl::Stage("Stage 1", std::vector<sl::Machine>{sl::Machine("M1", 1.f), sl::Machine("M1", 1.f)}),
			sl::Stage("Stage 2", std::vector<sl::Machine>{sl::Machine("M3", 4.f)})
		})
		, prod_line_0(std::move(stages))
		, t_j0(prod_line_0.stage_count(), "J0", 1.f, 30.f, 2.f)
		, t_j_empty(prod_line_empty.stage_count(), "", 0.f, 0.f)
	{

	}
};


TEST_F(TestJob, SetupTest)
{
	ASSERT_EQ(t_j0.name(), "J0");
	ASSERT_FLOAT_EQ(t_j0.release_date(), 1.f);
	ASSERT_FLOAT_EQ(t_j0.due_date(), 30.f);
	ASSERT_FLOAT_EQ(t_j0.weight(), 2.f);

	EXPECT_EQ(t_j0.available_stages(), prod_line_0.stage_count());
}

TEST_F(TestJob, FuncTest)
{
	EXPECT_EQ(t_j0.add_task(0, 1.f, 1.f).tasks().size(), 3);
	EXPECT_EQ(t_j0.add_task(1, 2.f, 2.f).tasks().size(), 3);
	EXPECT_EQ(t_j0.add_task(2, 3.f, 3.f).tasks().size(), 3);
	EXPECT_EQ(t_j0.add_task(3, 4.f, 4.f).tasks().size(), 3);
	EXPECT_EQ(t_j0.add_task(4, 4.f, 4.f).tasks().size(), 3);
	
	EXPECT_EQ(t_j_empty.available_stages(), prod_line_empty.stage_count());
	EXPECT_EQ(t_j_empty.available_stages(), 0);
	EXPECT_EQ(t_j_empty.add_task(0, 0.f, 0.f).tasks().size(), 0);
}


TEST_F(TestJob, FormatTest)
{
	EXPECT_EQ(std::format("{}", t_j0), "Job{name='J0', r=1, d=30, w=2}");
	EXPECT_EQ(std::format("{}", t_j_empty), "Job{name='', r=0, d=0, w=1}");
}
