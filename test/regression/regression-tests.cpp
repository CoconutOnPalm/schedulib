#include <schedulib/schedulib.hpp>
#include <gtest/gtest.h>
#include <yaml-cpp/yaml.h>

namespace
{
	constexpr double result_tolerance = 0.1;

	testing::AssertionResult compare_yaml(const YAML::Node& actual, const YAML::Node& expected, const std::string& path = {})
	{
		if (!actual || !expected) {
			return testing::AssertionFailure() << std::format("{}: missing results", path);
		}
		if (!actual.IsMap() || !expected.IsMap()) {
			return testing::AssertionFailure() << std::format("{}: results are not maps", path);
		}
		if (actual.size() != expected.size()) {
			return testing::AssertionFailure() << std::format("{}: result counts differ", path);
		}

		const std::array fields{
			"initial-makespan",
			"initial-tardiness",
			"improved-makespan",
			"improved-tardiness",
		};
		for (const auto& entry : expected) {
			const std::string result_name = entry.first.Scalar();
			const auto actual_result = actual[result_name];
			if (!actual_result) {
				return testing::AssertionFailure() << std::format("{}: missing result '{}'", path, result_name);
			}
			for (const auto field : fields) {
				const auto actual_value = actual_result[field];
				const auto expected_value = entry.second[field];
				if (!actual_value || !expected_value) {
					return testing::AssertionFailure() << std::format("{}.{}: missing field '{}'", path, result_name, field);
				}

				const double actual_number = std::stod(actual_value.Scalar());
				const double expected_number = std::stod(expected_value.Scalar());
				if (actual_number != expected_number) {
					SL_WARNING("{}: {} != {}", path, actual_number, expected_number);
				}
				if (std::abs(actual_number - expected_number) > result_tolerance) {
					return testing::AssertionFailure() << std::format("{}.{}.{}: values differ (act vs exp): ({} vs {})", path, result_name, field, actual_number, expected_number);
				}
			}
		}

		return testing::AssertionSuccess();
	}
}

const std::filesystem::path samples_dir = std::filesystem::path{__FILE__}.parent_path().parent_path() / "samples";
const std::filesystem::path golden_dir = std::filesystem::path{__FILE__}.parent_path() / "golden";
const std::filesystem::path artifact_dir = "test-artifacts/";

class RegressionTests : public testing::TestWithParam<std::filesystem::path> {
protected:

	struct TestResult {
		double initial_makespan;
		double initial_tardiness;
		double improved_makespan;
		double improved_tardiness;
	};

	struct TestCase {
		std::string name;
		sl::FlexibleFlowShop solver;
	};

	struct DispatchTest {
		std::string name;
		std::function<sl::Schedule(const sl::FlexibleFlowShop&, TestResult&)> func;
	};
	
	struct ImprovementTest {
		std::string name;
		std::function<void(sl::Schedule&, const sl::Neighborhood, TestResult&)> func;
	};

	static inline std::mt19937_64 gen{0};
	
	const inline static std::vector<sl::Neighborhood> neighborhoods = {
		sl::Neighborhood::Adjacent, sl::Neighborhood::Complete, sl::Neighborhood::N5
	};

	const inline  static std::vector<DispatchTest> dispatches = {
		{ "bpss", [](const sl::FlexibleFlowShop& solver, TestResult& result) {
				sl::Schedule schedule = solver.bpss(2.0, 2.0);
				result.initial_makespan = schedule.makespan();
				result.initial_tardiness = schedule.tardiness();
				return schedule;
			}
		},
		{ "erd", [](const sl::FlexibleFlowShop& solver, TestResult& result) {
				sl::Schedule schedule = solver.erd();
				result.initial_makespan = schedule.makespan();
				result.initial_tardiness = schedule.tardiness();
				return schedule;
			}
		},
		{ "edd", [](const sl::FlexibleFlowShop& solver, TestResult& result) {
				sl::Schedule schedule = solver.edd();
				result.initial_makespan = schedule.makespan();
				result.initial_tardiness = schedule.tardiness();
				return schedule;
			}
		},
		// { "rand", [](const sl::FlexibleFlowShop& solver, TestResult& result) {
		// 		sl::Schedule schedule = solver.random(RegressionTests::gen);
		// 		result.initial_makespan = schedule.makespan();
		// 		result.initial_tardiness = schedule.tardiness();
		// 		return schedule;
		// 	}
		// },
		{ "wspt", [](const sl::FlexibleFlowShop& solver, TestResult& result) {
				sl::Schedule schedule = solver.wspt();
				result.initial_makespan = schedule.makespan();
				result.initial_tardiness = schedule.tardiness();
				return schedule;
			}
		},
		{ "wlpt", [](const sl::FlexibleFlowShop& solver, TestResult& result) {
				sl::Schedule schedule = solver.wlpt();
				result.initial_makespan = schedule.makespan();
				result.initial_tardiness = schedule.tardiness();
				return schedule;
			}
		},
	};

	const inline static std::vector<ImprovementTest> heuristics = {
		{ "none", [](sl::Schedule& schedule, const sl::Neighborhood, TestResult& result) {
				result.improved_makespan = schedule.makespan();
				result.improved_tardiness = schedule.tardiness();
			}
		},
		{ "local-search", [](sl::Schedule& schedule, const sl::Neighborhood neighborhood, TestResult& result) {
				schedule.local_search(neighborhood, 100, 10);
				result.improved_makespan = schedule.makespan();
				result.improved_tardiness = schedule.tardiness();
			}
		},
		{ "tabu-search", [](sl::Schedule& schedule, const sl::Neighborhood neighborhood, TestResult& result) {
				schedule.tabu_search(neighborhood, 100, 10, 7);
				result.improved_makespan = schedule.makespan();
				result.improved_tardiness = schedule.tardiness();
			}
		},
		{ "simulated-annealing", [](sl::Schedule& schedule, const sl::Neighborhood neighborhood, TestResult& result) {
				schedule.simulated_annealing(neighborhood, 100, 10, 100, 0.95);
				result.improved_makespan = schedule.makespan();
				result.improved_tardiness = schedule.tardiness();
			}
		},
	};
	
	public:
	
	static std::vector<std::filesystem::path> sample_paths() {
		std::vector<std::filesystem::path> paths;
		std::filesystem::create_directories(artifact_dir);
		for (const auto& file : std::filesystem::directory_iterator{samples_dir}) {
			if (file.is_regular_file() && file.path().extension() == ".yaml") {
				paths.push_back(file.path());
			} else {
				SL_ERROR("{} is not a regular file", std::filesystem::relative(file.path()).string());
			}
		}
		return paths;
	}
};


TEST_P(RegressionTests, RunRegression) {
	std::filesystem::path sample_path = GetParam();
	const std::string name = sample_path.stem();

	auto solver_opt = sl::load_from_file<sl::YamlSerializer>(std::move(sample_path));
	ASSERT_TRUE(solver_opt.has_value());
	sl::FlexibleFlowShop solver = std::move(solver_opt.value());
	
	ASSERT_TRUE(neighborhoods.size() == static_cast<size_t>(sl::Neighborhood::_Count));

	toml::table results;
	for (const auto& [neighborhood, dispatch, heuristic] : std::views::cartesian_product(neighborhoods, dispatches, heuristics)) {
		TestResult result;
		sl::Schedule schedule = dispatch.func(solver, result);
		heuristic.func(schedule, neighborhood, result);

		const std::string case_name = std::format("{}-{}-{}-{}", name, neighborhood, dispatch.name, heuristic.name);
		results.insert(case_name, toml::table{
			{ "initial-makespan", result.initial_makespan },
			{ "initial-tardiness", result.initial_tardiness },
			{ "improved-makespan", result.improved_makespan },
			{ "improved-tardiness", result.improved_tardiness },
		});
	}

	toml::table document{{"results", std::move(results)}};
	const auto artifact_path = artifact_dir / (name + ".yaml");
	{
		std::ofstream artifact_file(artifact_path);
		artifact_file << toml::yaml_formatter{document};
	}

	const auto golden_path = golden_dir / (name + ".yaml");
	ASSERT_TRUE(std::filesystem::exists(golden_path));
	const YAML::Node artifact = YAML::LoadFile(artifact_path.string());
	const YAML::Node golden = YAML::LoadFile(golden_path.string());
	ASSERT_TRUE(artifact["results"]);
	ASSERT_TRUE(golden["results"]);
	EXPECT_TRUE(compare_yaml(artifact["results"], golden["results"], "results"));
}


INSTANTIATE_TEST_SUITE_P(
	Samples, 
	RegressionTests, 
	testing::ValuesIn(RegressionTests::sample_paths()), 
	[](const testing::TestParamInfo<std::filesystem::path>& info) {
		return info.param.stem().string();
	}
);
