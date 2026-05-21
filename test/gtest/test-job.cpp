#include <gtest/gtest.h>

#include <schedulib/schedulib.hpp>


class JobTest : public testing::Test
{
protected:

	// example 16.4.1 from M.L.Pinedo: Scheduling: Theory, Algorithms, and Systems [4th edition] 
	const std::vector<sl::Stage> stages;

	sl::ProductionLine t_prod_line_0;
	sl::ProductionLine t_prod_line_empty;

	sl::Job j0;
	sl::Job j_empty;

	JobTest()
		: stages({
			sl::Stage("Stage 1", std::vector<sl::Machine>{sl::Machine("M1", 4.f)}),
			sl::Stage("Stage 2", std::vector<sl::Machine>{sl::Machine("M2", 1.f), sl::Machine("M3", 1.f)}),
			sl::Stage("Stage 3", std::vector<sl::Machine>{sl::Machine("M4", 4.f)})
		})
		, t_prod_line_0(std::move(stages))
		, j0(t_prod_line_0, "J0", 1.f, 30.f, 2.f)
		, j_empty(t_prod_line_empty, "J empty", 0.f, 0.f)
	{

	}
};


TEST_F(JobTest, TestSetup)
{
	ASSERT_EQ(j0.name, "J0");
	ASSERT_FLOAT_EQ(j0.release_date, 1.f);
	ASSERT_FLOAT_EQ(j0.due_date, 30.f);
	ASSERT_FLOAT_EQ(j0.weight, 2.f);

	EXPECT_EQ(j0.available_stages(), t_prod_line_0.stage_count());
	EXPECT_TRUE(j0.add_task(0, 1.f));
	EXPECT_TRUE(j0.add_task(1, 2.f));
	EXPECT_TRUE(j0.add_task(2, 3.f));
	EXPECT_FALSE(j0.add_task(3, 4.f));
	EXPECT_FALSE(j0.add_task(4, 4.f));
	
	EXPECT_EQ(j_empty.available_stages(), t_prod_line_empty.stage_count());
	EXPECT_EQ(j_empty.available_stages(), 0);
	EXPECT_FALSE(j_empty.add_task(0, 0.f));
}
