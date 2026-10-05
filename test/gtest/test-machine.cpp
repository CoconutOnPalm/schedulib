#include <gtest/gtest.h>

#include <schedulib/production-line/machine.hpp>


TEST(TestMachine, TestCompares)
{
	sl::Machine machine("M0");
	sl::Machine same_machine("M0", 1.0);
	sl::Machine copied_machine(machine);
	sl::Machine faster_machine("M1", 2.0);
	sl::Machine empty_machine("");
	sl::Machine zero_speed_machine("M0", 0.0);

	EXPECT_EQ(machine.name(), "M0");
	EXPECT_FLOAT_EQ(machine.speed(), 1.0);
	EXPECT_EQ(same_machine.name(), "M0");
	EXPECT_FLOAT_EQ(same_machine.speed(), 1.0);
	EXPECT_EQ(faster_machine.name(), "M1");
	EXPECT_FLOAT_EQ(faster_machine.speed(), 2.0);
	EXPECT_EQ(empty_machine.name(), "");
	EXPECT_FLOAT_EQ(empty_machine.speed(), 1.0);

	EXPECT_EQ(machine, same_machine);
	EXPECT_EQ(machine, copied_machine);
	EXPECT_EQ(same_machine, copied_machine);
	EXPECT_NE(machine, faster_machine);
	EXPECT_NE(machine, zero_speed_machine);
}

TEST(TestMachine, TestStoresNonPositiveSpeed)
{
	sl::Machine zero_speed_machine("M0", 0.0);

	EXPECT_EQ(zero_speed_machine.name(), "M0");
	EXPECT_FLOAT_EQ(zero_speed_machine.speed(), 0.0);
}

TEST(TestMachine, TestFormats)
{
	sl::Machine machine("M0");
	sl::Machine faster_machine("M1", 2.0);
	sl::Machine empty_machine("");
	sl::Machine zero_speed_machine("M0", 0.0);

	EXPECT_EQ(std::format("{}", machine), "Machine{name='M0', v=1}");
	EXPECT_EQ(std::format("{}", faster_machine), "Machine{name='M1', v=2}");
	EXPECT_EQ(std::format("{}", empty_machine), "Machine{name='', v=1}");
	EXPECT_EQ(std::format("{}", zero_speed_machine), "Machine{name='M0', v=0}");
}