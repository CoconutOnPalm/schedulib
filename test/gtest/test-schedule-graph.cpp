#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <schedulib/schedulib.hpp>
#include <schedulib/schedule/schedule-graph.hpp>


class TestScheduleGraph : public testing::Test
{
protected:

	const std::vector<sl::Stage> stages_0;
	const std::vector<sl::Stage> stages_1;
	const std::vector<sl::Stage> stages_2;
	const std::vector<sl::Stage> stages_empty;

	const sl::ProductionLine prod_line_0;
	const sl::ProductionLine prod_line_1;
	const sl::ProductionLine prod_line_2;

	const std::vector<sl::Job> jobs_0;
	const std::vector<sl::Job> jobs_1;
	const std::vector<sl::Job> jobs_2;
	const std::vector<sl::Job> jobs_empty;

	sl::_internal::ScheduleGraph graph_0;
	sl::_internal::ScheduleGraph graph_1;
	sl::_internal::ScheduleGraph graph_2;
	sl::_internal::ScheduleGraph graph_empty;


	TestScheduleGraph()
		: stages_0({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 2.f)}) })
		, stages_1({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 1.f), sl::Machine("M1", 2.f)}) })
		, stages_2({ sl::Stage("Stage 0", std::vector<sl::Machine>{sl::Machine("M0", 2.f), sl::Machine("M1", 2.f)}) })
		, stages_empty({ sl::Stage("Stage empty", std::vector<sl::Machine>{}) })
		, prod_line_0(std::move(stages_0))
		, prod_line_1(std::move(stages_1))
		, prod_line_2(std::move(stages_2))
		, jobs_0(std::vector<sl::Job>{
			sl::Job(prod_line_0.stage_count(), "J0",  5, 0, std::span<const sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_0.stage_count(), "J1", 15, 0, std::span<const sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_0.stage_count(), "J2", 25, 0, std::span<const sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_0.stage_count(), "J3", 35, 0, std::span<const sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_0.stage_count(), "J4", 45, 0, std::span<const sl::Task>{sl::Task{0, 40, 40, 4}}),
		})
		, jobs_1(std::vector<sl::Job>{
			sl::Job(prod_line_1.stage_count(), "J0", 5, 6, std::span<const sl::Task>{sl::Task{0, 4, 1, 0}}, 2), // machine speed not affecting p
		})
		, jobs_2(std::vector<sl::Job>{
			sl::Job(prod_line_2.stage_count(), "J0",  5, 0, std::span<const sl::Task>{sl::Task{0, 00, 00, 0}}),
			sl::Job(prod_line_2.stage_count(), "J1", 15, 0, std::span<const sl::Task>{sl::Task{0, 10, 10, 1}}),
			sl::Job(prod_line_2.stage_count(), "J2", 25, 0, std::span<const sl::Task>{sl::Task{0, 20, 20, 2}}),
			sl::Job(prod_line_2.stage_count(), "J3", 35, 0, std::span<const sl::Task>{sl::Task{0, 30, 30, 3}}),
			sl::Job(prod_line_2.stage_count(), "J4", 45, 0, std::span<const sl::Task>{sl::Task{0, 40, 40, 4}}),
		})
		, graph_0(stages_0.size(), jobs_0, std::vector<sl::index_t>{0, 1, 2, 3, 4})
		, graph_1(stages_1.size(), jobs_1, std::vector<sl::index_t>{0, 1, 2, 3, 4})
		, graph_2(stages_2.size(), jobs_2, std::vector<sl::index_t>{0, 1, 2, 3, 4})
		, graph_empty(0, jobs_empty, {})
	{

	}
};



TEST_F(TestScheduleGraph, SetupTest)
{
	
}


TEST_F(TestScheduleGraph, FuncTest)
{
	EXPECT_FLOAT_EQ(graph_1.add_task(0, 0, sl::_internal::null_index, 1, jobs_1[0][0].processing_time()).value_or(0), 9);
	EXPECT_FLOAT_EQ(graph_1.makespan_at(0, 0).value_or(0), 9.f);
	EXPECT_FLOAT_EQ(graph_1.tardiness_at(0).value_or(0), 6.f);
	EXPECT_FALSE(graph_1.add_task(1, 0, 0, 0, 0).has_value());
	EXPECT_FALSE(graph_1.add_task(0, 1, 0, 0, 0).has_value());
	EXPECT_FALSE(graph_1.add_task(0, 0, 1, 0, 0).has_value());
	// make sure nothing changed
	EXPECT_FLOAT_EQ(graph_1.makespan_at(0, 0).value_or(0), 9.f);
	EXPECT_FLOAT_EQ(graph_1.tardiness_at(0).value_or(0), 6.f);

	EXPECT_FALSE(graph_empty.add_task(0, 0, sl::_internal::null_index, 0, 1).has_value());
	EXPECT_FALSE(graph_empty.makespan_at(0, 0).has_value());
	EXPECT_FALSE(graph_empty.tardiness_at(0).has_value());
}


TEST_F(TestScheduleGraph, IOTest)
{
// 	EXPECT_FLOAT_EQ(graph_1.add_task(0, 0, sl::_internal::null_index, 1, jobs_1[0][0].processing_time()).value_or(0), 9);
// 	const std::string expected_1_toml = 
// R"""([environment]
// job-count = 1
// stage-count = 1

//     [[environment.jobs]]
//     due = 6.0
//     index = 0
//     name = 'J0'
//     release = 5.0
//     weight = 2.0

//     [[environment.stages]]
//     index = 0
//     name = 'Stage 0'

//         [[environment.stages.machines]]
//         index = 0
//         name = 'M0'
//         v = 1.0

//         [[environment.stages.machines]]
//         index = 1
//         name = 'M1'
//         v = 2.0

// [[schedule]]
// stage = 'Stage 0'

//     [[schedule.tasks]]
//     finish = 9.0
//     index = 0
//     machine = 'M1'
//     name = 'J0'
//     p = 4.0
//     s = 0.0
//     start = 5.0)""";

// 	const std::string expected_1_yaml = 
// R"""(environment: 
//   job-count: 1
//   jobs: 
//     - due: 6.0
//       index: 0
//       name: J0
//       release: 5.0
//       weight: 2.0
//   stage-count: 1
//   stages: 
//     - index: 0
//       machines: 
//         - index: 0
//           name: M0
//           v: 1.0
//         - index: 1
//           name: M1
//           v: 2.0
//       name: 'Stage 0'
// schedule: 
//   - stage: 'Stage 0'
//     tasks: 
//       - finish: 9.0
//         index: 0
//         machine: M1
//         name: J0
//         p: 4.0
//         s: 0.0
//         start: 5.0)""";

// 	const std::string expected_1_json = 
// R"""({
//     "environment" : {
//         "job-count" : 1,
//         "jobs" : [
//             {
//                 "due" : 6.0,
//                 "index" : 0,
//                 "name" : "J0",
//                 "release" : 5.0,
//                 "weight" : 2.0
//             }
//         ],
//         "stage-count" : 1,
//         "stages" : [
//             {
//                 "index" : 0,
//                 "machines" : [
//                     {
//                         "index" : 0,
//                         "name" : "M0",
//                         "v" : 1.0
//                     },
//                     {
//                         "index" : 1,
//                         "name" : "M1",
//                         "v" : 2.0
//                     }
//                 ],
//                 "name" : "Stage 0"
//             }
//         ]
//     },
//     "schedule" : [
//         {
//             "stage" : "Stage 0",
//             "tasks" : [
//                 {
//                     "finish" : 9.0,
//                     "index" : 0,
//                     "machine" : "M1",
//                     "name" : "J0",
//                     "p" : 4.0,
//                     "s" : 0.0,
//                     "start" : 5.0
//                 }
//             ]
//         }
//     ]
// })""";


// 	std::stringstream graph_1_toml;
// 	std::stringstream graph_1_yaml;
// 	std::stringstream graph_1_json;
// 	toml::table graph_1_table = graph_1.dump(std::make_shared<const sl::ProductionLine>(prod_line_1)).value_or(toml::table{});
// 	graph_1_toml << toml::toml_formatter{graph_1_table};
// 	graph_1_yaml << toml::yaml_formatter{graph_1_table};
// 	graph_1_json << toml::json_formatter{graph_1_table};
// 	EXPECT_EQ(graph_1_toml.str(), expected_1_toml);
// 	EXPECT_EQ(graph_1_yaml.str(), expected_1_yaml);
// 	EXPECT_EQ(graph_1_json.str(), expected_1_json);

	const std::string expected_empty_toml = 
R"""(schedule = []

[environment]
job-count = 0
jobs = []
stage-count = 1

    [[environment.stages]]
    index = 0
    name = 'Stage 0'

        [[environment.stages.machines]]
        index = 0
        name = 'M0'
        v = 1.0

        [[environment.stages.machines]]
        index = 1
        name = 'M1'
        v = 2.0)""";

	const std::string expected_empty_yaml = 
R"""(environment: 
  job-count: 0
  jobs: []
  stage-count: 1
  stages: 
    - index: 0
      machines: 
        - index: 0
          name: M0
          v: 1.0
        - index: 1
          name: M1
          v: 2.0
      name: 'Stage 0'
schedule: [])""";

	const std::string expected_empty_json = 
R"""({
    "environment" : {
        "job-count" : 0,
        "jobs" : [],
        "stage-count" : 1,
        "stages" : [
            {
                "index" : 0,
                "machines" : [
                    {
                        "index" : 0,
                        "name" : "M0",
                        "v" : 1.0
                    },
                    {
                        "index" : 1,
                        "name" : "M1",
                        "v" : 2.0
                    }
                ],
                "name" : "Stage 0"
            }
        ]
    },
    "schedule" : []
})""";

	std::stringstream graph_empty_toml;
	std::stringstream graph_empty_yaml;
	std::stringstream graph_empty_json;
	// ASSERT_FALSE(graph_empty.dump(nullptr).has_value());
	toml::table graph_empty_table = graph_empty.dump(std::make_shared<const sl::ProductionLine>(prod_line_1)).value_or(toml::table{});
	graph_empty_toml << toml::toml_formatter{graph_empty_table};
	graph_empty_yaml << toml::yaml_formatter{graph_empty_table};
	graph_empty_json << toml::json_formatter{graph_empty_table};
	EXPECT_EQ(graph_empty_toml.str(), expected_empty_toml);
	EXPECT_EQ(graph_empty_yaml.str(), expected_empty_yaml);
	EXPECT_EQ(graph_empty_json.str(), expected_empty_json);
}
