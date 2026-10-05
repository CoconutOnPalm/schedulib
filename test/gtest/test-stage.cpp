#include <gtest/gtest.h>

#include <schedulib/production-line/stage.hpp>


class TestStage : public testing::Test
{
protected:

	std::vector<sl::Machine> machines;

	sl::Stage t_stage_0; // move constructor
	sl::Stage t_stage_0_a;
	sl::Stage t_stage_1; // span constructor
	sl::Stage t_stage_2;
	sl::Stage t_stage_2_a;
	sl::Stage t_stage_empty;
	sl::Stage t_stage_big;

	constexpr static size_t big_stage = 100'000;

	TestStage()
		: machines({sl::Machine("M0"), sl::Machine("M1", 2.0), sl::Machine("M2", 4.0)})
		, t_stage_0("S0", std::move(std::vector<sl::Machine>(machines)))
		, t_stage_0_a(t_stage_0)
		, t_stage_1("S1", std::span<const sl::Machine>{machines})
		, t_stage_2("S2")
		, t_stage_2_a("S2")
		, t_stage_empty("empty")
		, t_stage_big("big")
	{
		for (const sl::Machine& machine : machines) {
			t_stage_2.add_machine(machine);
		}

		for (const sl::Machine& machine : machines) {
			t_stage_2_a.add_machine(machine.name(), machine.speed());
		}

		for (size_t i = 0; i < big_stage; i++) {
			t_stage_big.add_machine(std::format("M{}", i));
		}
	}
};


TEST_F(TestStage, TestCompares) {
	// == operator is transitive
	ASSERT_EQ(t_stage_0.machine_count(), machines.size()) << "invalid stage count";
	ASSERT_EQ(t_stage_1.machine_count(), machines.size()) << "invalid stage count";
	ASSERT_EQ(t_stage_2.machine_count(), machines.size()) << "invalid stage count";

	ASSERT_EQ(t_stage_0.machines(), t_stage_1.machines()) << std::format("left={}, right={}", t_stage_0, t_stage_1);
	ASSERT_EQ(t_stage_0.machines(), t_stage_2.machines()) << std::format("left={}, right={}", t_stage_0, t_stage_2);
	ASSERT_EQ(t_stage_1.machines(), t_stage_2.machines()) << std::format("left={}, right={}", t_stage_1, t_stage_2);
	ASSERT_EQ(t_stage_2, t_stage_2_a) << std::format("left={}, right={}", t_stage_2, t_stage_2_a);

	sl::Stage copy = t_stage_0;
	ASSERT_EQ(sl::Stage(std::move(copy)), t_stage_0);
	ASSERT_EQ(t_stage_0, t_stage_0_a);


	EXPECT_EQ(t_stage_0.machine_count(), 3);
	EXPECT_EQ(t_stage_empty.machine_count(), 0);
	EXPECT_EQ(t_stage_big.machine_count(), big_stage);
}

TEST_F(TestStage, TestAccessesMachines) {
	ASSERT_EQ(t_stage_0.machine_count(), 3);

	EXPECT_EQ(t_stage_0.name(), "S0");
	EXPECT_EQ(t_stage_0.machine(0), machines[0]);
	EXPECT_EQ(t_stage_0.machine(1), machines[1]);
	EXPECT_EQ(t_stage_0.machine(2), machines[2]);
	EXPECT_EQ(t_stage_0.machines(), machines);
}

TEST_F(TestStage, TestAddsMachines) {
	sl::Stage stage("stage");

	EXPECT_EQ(&stage.add_machine("M0"), &stage);
	EXPECT_EQ(&stage.add_machine(sl::Machine("M1", 2.0)), &stage);
	const sl::Machine machine("M2", 4.0);
	EXPECT_EQ(&stage.add_machine(machine), &stage);

	ASSERT_EQ(stage.machine_count(), 3);
	EXPECT_EQ(stage.machine(0), sl::Machine("M0"));
	EXPECT_EQ(stage.machine(1), sl::Machine("M1", 2.0));
	EXPECT_EQ(stage.machine(2), machine);
}


TEST_F(TestStage, TestThroughputCalculation)
{
	EXPECT_FLOAT_EQ(t_stage_0.machine_speed(), (1.0 + 2.0 + 4.0));
	EXPECT_FLOAT_EQ(t_stage_0.avg_machine_speed(), (1.0 + 2.0 + 4.0) / 3.0);

	EXPECT_FLOAT_EQ(t_stage_empty.machine_speed(), 0.0);
	EXPECT_FLOAT_EQ(t_stage_empty.avg_machine_speed(), 0.0);

	EXPECT_FLOAT_EQ(t_stage_big.machine_speed(), static_cast<sl::time_t>(big_stage));
	EXPECT_FLOAT_EQ(t_stage_big.avg_machine_speed(), 1.0);
}



TEST_F(TestStage, TestFormats) {
	const std::string stage_0_str = "Stage{name='S0', machines=[Machine{name='M0', v=1}, Machine{name='M1', v=2}, Machine{name='M2', v=4}]}";
	const std::string stage_big_str = std::format("Stage{{name='big', machines=[Machine{{name='M0', v=1}}, Machine{{name='M1', v=1}}, Machine{{name='M2', v=1}}, "
		"and {} more ...]}}"
		, big_stage - 3);

	EXPECT_EQ(std::format("{}", t_stage_0), stage_0_str);
	EXPECT_EQ(std::format("{}", t_stage_empty), "Stage{name='empty', machines=[]}");
	EXPECT_EQ(std::format("{}", t_stage_big), stage_big_str);
}