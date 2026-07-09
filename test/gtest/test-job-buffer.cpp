#include <gtest/gtest.h>
#include <schedulib/job/job-buffer.hpp>


class TestJobBuffer : public testing::Test
{
protected:

	const std::vector<sl::Stage> stages;

	sl::ProductionLine prod_line_0;
	sl::ProductionLine prod_line_empty;

	sl::JobBuffer jb_0;
	sl::JobBuffer jb_0_a;
	sl::JobBuffer jb_1;
	sl::JobBuffer jb_empty;

	TestJobBuffer()
		: stages({
			sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 4.f)}),
			sl::Stage("Stage 1", std::vector<sl::Machine>{sl::Machine("M1", 1.f), sl::Machine("M1", 1.f)}),
			sl::Stage("Stage 2", std::vector<sl::Machine>{sl::Machine("M3", 4.f)})
		})
		, prod_line_0(std::move(stages))
		, jb_0(prod_line_0, 3)
		, jb_0_a(jb_0)
		, jb_1(prod_line_0)
		, jb_empty(prod_line_empty)
	{}
};


TEST_F(TestJobBuffer, SetupTest)
{
	EXPECT_TRUE(jb_0.jobs().empty());
	EXPECT_TRUE(jb_1.jobs().empty());
	EXPECT_EQ(jb_0_a.jobs(), jb_0.jobs());
	EXPECT_TRUE(jb_empty.jobs().empty());
}

TEST_F(TestJobBuffer, FuncTest)
{
	ASSERT_NO_FATAL_FAILURE(
		jb_0.push("job 0", 1, 10)
			.add_task(10, 20, "job 0")
			.add_task(20, 20, "job 0")
			.add_task(30, 30, "job 0")
	);

	auto& jobs = jb_0.jobs();
	EXPECT_EQ(jobs[0], sl::Task(0, 10, 20, "job 0"));
	EXPECT_EQ(jobs[1], sl::Task(1, 10, 20, "job 0"));
	EXPECT_EQ(jobs[2], sl::Task(2, 10, 20, "job 0"));
}