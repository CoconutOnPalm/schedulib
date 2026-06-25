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
	sl::ProductionLine t_prod_line_2_a;
	sl::ProductionLine t_prod_line_empty;
	sl::ProductionLine t_prod_line_big;

	constexpr static size_t big_line = 100'000;

	ProductionLineTest()
		: stages({
			sl::Stage("Stage 1", std::vector<sl::Machine>{sl::Machine("M1", 4.f)}),
			sl::Stage("Stage 2", std::vector<sl::Machine>{sl::Machine("M2", 1.f), sl::Machine("M3", 1.f)}),
			sl::Stage("Stage 3", std::vector<sl::Machine>{sl::Machine("M4", 4.f)})
		})
		, t_prod_line_0(std::move(std::vector<sl::Stage>(stages)))
		, t_prod_line_0_a(t_prod_line_0)
		, t_prod_line_1(std::span<const sl::Stage>{stages})
	{
		for (const sl::Stage& stage : stages) {
			t_prod_line_2.add_stage(stage);
		}

		for (const sl::Stage& stage : stages) {
			t_prod_line_2_a.add_stage(stage.name(), stage.machines());
		}

		for (size_t i = 0; i < big_line; i++) {
			t_prod_line_big.add_stage(std::format("Stage {}", i), std::move(std::vector<sl::Machine>{sl::Machine(std::format("M0"))}));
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
	ASSERT_EQ(t_prod_line_2, t_prod_line_2_a) << std::format("left={}, right={}", t_prod_line_2, t_prod_line_2_a);

	sl::ProductionLine copy = t_prod_line_0;
	ASSERT_EQ(sl::ProductionLine(std::move(copy)), t_prod_line_0);
	ASSERT_EQ(t_prod_line_0, t_prod_line_0_a);


	EXPECT_EQ(t_prod_line_0.machine_count(), 4);
	EXPECT_EQ(t_prod_line_0.stage_count(), 3);

	EXPECT_EQ(t_prod_line_empty.machine_count(), 0);
	EXPECT_EQ(t_prod_line_empty.stage_count(), 0);

	EXPECT_EQ(t_prod_line_big.machine_count(), big_line);
	EXPECT_EQ(t_prod_line_big.stage_count(), big_line);
}



TEST_F(ProductionLineTest, TestFormat) {
	const std::string prod_line_0_str = 
		"ProductionLine{#machines=4, stages=["
			"Stage{name='Stage 1', machines=[Machine{name='M1', v=4}]}, "
			"Stage{name='Stage 2', machines=[Machine{name='M2', v=1}, Machine{name='M3', v=1}]}, "
			"Stage{name='Stage 3', machines=[Machine{name='M4', v=4}]}"
		"]}";
	const std::string prod_line_big_str = std::format(
		"ProductionLine{{#machines={}, stages=["
			"Stage{{name='Stage 0', machines=[Machine{{name='M0', v=1}}]}}, "
			"Stage{{name='Stage 1', machines=[Machine{{name='M0', v=1}}]}}, "
			"Stage{{name='Stage 2', machines=[Machine{{name='M0', v=1}}]}}, "
			"and {} more ..."
		"]}}", big_line, big_line - 3);

	EXPECT_EQ(std::format("{}", t_prod_line_0), prod_line_0_str);
	EXPECT_EQ(std::format("{}", t_prod_line_empty), "ProductionLine{#machines=0, stages=[]}");
	EXPECT_EQ(std::format("{}", t_prod_line_big), prod_line_big_str);
}