#include <gtest/gtest.h>
#include <schedulib/job/job-buffer.hpp>


class TestJobBuffer : public testing::Test
{
public:

	constexpr static inline size_t job_count = 3;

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
		, jb_0(prod_line_0.stage_count(), job_count)
		, jb_0_a(jb_0)
		, jb_1(prod_line_0.stage_count())
		, jb_empty(prod_line_empty.stage_count())
	{}
};


TEST_F(TestJobBuffer, SetupTest)
{
	EXPECT_TRUE(jb_0.jobs()->empty());
	EXPECT_TRUE(jb_1.jobs()->empty());
	EXPECT_EQ(*jb_0_a.jobs(), *jb_0.jobs());
	EXPECT_TRUE(jb_empty.jobs()->empty());
}

TEST_F(TestJobBuffer, FuncTest)
{
	// ASSERT_NO_FATAL_FAILURE(
	// 	jb_0.push("job 0", 1, 10)
	// 		.add_task(10, 10, "job 0")
	// 		.add_task(20, 20, "job 0")
	// 		.add_task(30, 30, "job 0")
	// );
	// ASSERT_NO_FATAL_FAILURE(
	// 	jb_0.push("job 1", 1, 10)
	// 		.add_task(10, 10, "job 1")
	// 		.add_task(20, 20, "job 1")
	// 		.add_task(30, 30, "job 1")
	// );
	// ASSERT_NO_FATAL_FAILURE(
	// 	jb_0.push("job 2", 2, 20)
	// 		.add_task(10, 10, "job 2")
	// 		.add_task(20, 20, "job 2")
	// 		.add_task(30, 30, "job 2")
	// );

	auto& jobs = *jb_0.jobs();
	
	ASSERT_EQ(jobs.size(), TestJobBuffer::job_count);
	for (size_t i = 0; i < TestJobBuffer::job_count; i++) {
		const std::string job_str = std::format("job {}", i);
		const uint64_t family_hash = std::hash<std::string_view>{}(std::string_view{job_str});
		EXPECT_EQ(jobs[i][0], sl::Task(0, 10.f, 10.f, family_hash));
		EXPECT_EQ(jobs[i][1], sl::Task(1, 20.f, 20.f, family_hash));
		EXPECT_EQ(jobs[i][2], sl::Task(2, 30.f, 30.f, family_hash));
	}
}