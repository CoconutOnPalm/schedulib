#include <gtest/gtest.h>

#include <schedulib/production-line/production-line.hpp>


class ProductionLineTest : public testing::Test
{
protected:

	// example 16.4.1 from M.L.Pinedo: Scheduling: Theory, Algorithms, and Systems [4th edition] 
	const std::vector<sl::Stage> stages;

	sl::ProductionLine t_prod_line_0; // move constructor
	sl::ProductionLine t_prod_line_0_a;
	sl::ProductionLine t_prod_line_1; // span constructor
	sl::ProductionLine t_prod_line_2;
	sl::ProductionLine t_prod_line_empty;

	ProductionLineTest()
		: stages({
			sl::Stage("Stage 1", std::vector<sl::Machine>{sl::Machine("M1", 4.f)}),
			sl::Stage("Stage 2", std::vector<sl::Machine>{sl::Machine("M2", 1.f), sl::Machine("M3", 1.f)}),
			sl::Stage("Stage 3", std::vector<sl::Machine>{sl::Machine("M4", 4.f)})
		})
		, t_prod_line_0(stages)
		, t_prod_line_0_a(t_prod_line_0)
		, t_prod_line_1(std::span<const sl::Stage>{stages})
	{
		for (const sl::Stage& stage : stages) {
			t_prod_line_2.add_stage(stage);
		}
	}
};


TEST_F(ProductionLineTest, TestSetup) {
	// == operator is transitive

	ASSERT_EQ(t_prod_line_0.stage_count(), stages.size()) << "invalid stage count";
	ASSERT_EQ(t_prod_line_1.stage_count(), stages.size()) << "invalid stage count";
	ASSERT_EQ(t_prod_line_2.stage_count(), stages.size()) << "invalid stage count";

	ASSERT_EQ(t_prod_line_0, t_prod_line_1) << std::format("left={}, right={}", t_prod_line_0, t_prod_line_1);
	ASSERT_EQ(t_prod_line_0, t_prod_line_2) << std::format("left={}, right={}", t_prod_line_0, t_prod_line_2);
	ASSERT_EQ(t_prod_line_1, t_prod_line_2) << std::format("left={}, right={}", t_prod_line_1, t_prod_line_2);

	sl::ProductionLine copy = t_prod_line_0;
	ASSERT_EQ(sl::ProductionLine(std::move(copy)), t_prod_line_0);
	ASSERT_EQ(t_prod_line_0, t_prod_line_0_a);


	EXPECT_EQ(t_prod_line_0.machine_count(), 4);
	EXPECT_EQ(t_prod_line_0.stage_count(), 3);

	EXPECT_EQ(t_prod_line_empty.machine_count(), 0);
	EXPECT_EQ(t_prod_line_empty.stage_count(), 0);
}