#include <gtest/gtest.h>

#include <schedulib/production-line/machine.hpp>


class TestMachine : public testing::Test
{
protected:

	sl::Machine t_m0;
	sl::Machine t_m0_a;
	sl::Machine t_m0_b;
	sl::Machine t_m1;
	sl::Machine t_m_empty;

	TestMachine()
		: t_m0("M0")
		, t_m0_a("M0", 1.f)
		, t_m0_b(t_m0)
		, t_m1("M1", 2.f)
		, t_m_empty("")
	{
	}
};


TEST_F(TestMachine, SetupTest) 
{
	EXPECT_EQ(t_m0.name(), "M0");
	EXPECT_FLOAT_EQ(t_m0.speed(), 1.f);

	EXPECT_EQ(t_m0, t_m0_a);
	EXPECT_EQ(t_m0, t_m0_b);
	EXPECT_EQ(t_m0_a, t_m0_b);

	EXPECT_EQ(t_m1.name(), "M1");
	EXPECT_FLOAT_EQ(t_m1.speed(), 2.f);

	EXPECT_EQ(t_m_empty.name(), "");
	EXPECT_FLOAT_EQ(t_m_empty.speed(), 1.f);
}


TEST_F(TestMachine, FormatTest) 
{
	EXPECT_EQ(std::format("{}", t_m0), "Machine{name='M0', v=1}");
	EXPECT_EQ(std::format("{}", t_m1), "Machine{name='M1', v=2}");
	EXPECT_EQ(std::format("{}", t_m_empty), "Machine{name='', v=1}");
}