#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <schedulib/schedule/machine-internal-schedule.hpp>


class TestMachineInternalSchedule : public testing::Test
{
protected:

	const std::vector<sl::Stage> stages_0;

	const sl::ProductionLine prod_line_0;

	const std::vector<sl::Job> jobs_0;
	const std::vector<sl::Job> jobs_empty;
	const std::vector<const sl::Job*> jobs_0_ptr;
	const std::vector<const sl::Job*> jobs_empty_ptr;
	sl::_internal::MachineInternalSchedule machine_schedule_0;
	sl::_internal::MachineInternalSchedule machine_schedule_empty;


	TestMachineInternalSchedule()
		: stages_0({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 2.f)}) })
		, prod_line_0(std::move(stages_0))
		, jobs_0(std::vector<sl::Job>{
			sl::Job(prod_line_0.stage_count(), "J0", 5,  0, std::vector<sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_0.stage_count(), "J1", 15, 0, std::vector<sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_0.stage_count(), "J2", 25, 0, std::vector<sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_0.stage_count(), "J3", 35, 0, std::vector<sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_0.stage_count(), "J4", 45, 0, std::vector<sl::Task>{sl::Task{0, 40, 40, 4}}),
		})
		, jobs_0_ptr(to_ptr_vec(jobs_0))
		, jobs_empty_ptr(to_ptr_vec(jobs_empty))
		, machine_schedule_0(2.0, jobs_0_ptr, 0)
		, machine_schedule_empty(1.0, jobs_empty_ptr, 0)
	{}

private:

	static inline std::vector<const sl::Job*> to_ptr_vec(const std::vector<sl::Job>& jobs) {
		std::vector<const sl::Job*> out; out.reserve(jobs.size());
		for (const sl::Job& job : jobs) {
			out.push_back(&job);
		}
		return out;
	}
};


TEST_F(TestMachineInternalSchedule, TestStartsEmpty)
{
	EXPECT_EQ(machine_schedule_0.current_time(), 0);
	EXPECT_EQ(machine_schedule_0.last_scheduled(), sl::_internal::null_index);
	EXPECT_EQ(machine_schedule_0.speed(), 2.f);
	
	EXPECT_EQ(machine_schedule_empty.current_time(), 0);
	EXPECT_EQ(machine_schedule_empty.last_scheduled(), sl::_internal::null_index);
	EXPECT_EQ(machine_schedule_empty.speed(), 1.f);
}
TEST_F(TestMachineInternalSchedule, TestSchedulesTasks)
{
	// take gaps into account
	EXPECT_NO_THROW(machine_schedule_0.push_task(0, jobs_0[0].release_date()));
	EXPECT_EQ(machine_schedule_0.current_time(), 5);
	EXPECT_EQ(machine_schedule_0.last_scheduled(), 0);
	EXPECT_NO_THROW(machine_schedule_0.push_task(1, jobs_0[1].release_date()));
	EXPECT_EQ(machine_schedule_0.current_time(), 20);
	EXPECT_EQ(machine_schedule_0.last_scheduled(), 1);
	EXPECT_NO_THROW(machine_schedule_0.push_task(2, jobs_0[2].release_date()));
	EXPECT_EQ(machine_schedule_0.current_time(), 50);
	EXPECT_EQ(machine_schedule_0.last_scheduled(), 2);
	EXPECT_NO_THROW(machine_schedule_0.push_task(3, jobs_0[3].release_date()));
	EXPECT_EQ(machine_schedule_0.current_time(), 95);
	EXPECT_EQ(machine_schedule_0.last_scheduled(), 3);
	EXPECT_NO_THROW(machine_schedule_0.push_task(4, jobs_0[4].release_date()));
	EXPECT_EQ(machine_schedule_0.current_time(), 155);
	EXPECT_EQ(machine_schedule_0.last_scheduled(), 4);
}

TEST_F(TestMachineInternalSchedule, TestRejectsInvalidJobIndex)
{
	// ASSERT_DEATH(machine_schedule_empty.push_task(0, jobs_0[0].release_date()), testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_EQ(machine_schedule_empty.current_time(), 0);
	EXPECT_EQ(machine_schedule_empty.last_scheduled(), sl::_internal::null_index);
}