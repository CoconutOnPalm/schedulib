#include <schedulib/schedulib.hpp>
#include <gtest/gtest.h>
#include <yaml-cpp/yaml.h>

#include "../utils.hpp"

constexpr double result_tolerance = 0.1;

const std::filesystem::path golden_dir = std::filesystem::path{__FILE__}.parent_path() / "golden";
const std::filesystem::path artifact_dir = "test-artifacts/";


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

	const std::array<std::string_view, 4> fields {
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
		for (const std::string_view field : fields) {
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
			EXPECT_FLOAT_EQ(actual_number, expected_number) << field;
			// EXPECT_TRUE(std::abs(actual_number - expected_number) > result_tolerance);
			// if (std::abs(actual_number - expected_number) > result_tolerance) {
			// 	return testing::AssertionFailure() << std::format("{}.{}.{}: values differ (act vs exp): ({} vs {})", path, result_name, field, actual_number, expected_number);
			// }
		}
	}

	return testing::AssertionSuccess();
}

// wrapper around std::filesystem::path so gtest doesn't override the formatting
struct RegressionPath { 
	RegressionPath(const std::filesystem::path& path) : path(path) {}
	std::filesystem::path path; 
};
class RegressionTests : public testing::TestWithParam<RegressionPath> {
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
		sl::Neighborhood::N5,
		sl::Neighborhood::Adjacent, 
		// sl::Neighborhood::Complete, 
	};

	const inline  static std::vector<DispatchTest> dispatches = {
		{ "bpss", [](const sl::FlexibleFlowShop& solver, TestResult& result) {
				sl::Schedule schedule = solver.bpss(2.0);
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
				schedule.local_search(neighborhood, 5, 1, 1);
				result.improved_makespan = schedule.makespan();
				result.improved_tardiness = schedule.tardiness();
			}
		},
		{ "tabu-search", [](sl::Schedule& schedule, const sl::Neighborhood neighborhood, TestResult& result) {
				schedule.tabu_search(neighborhood, 100, 10, 7, 1);
				result.improved_makespan = schedule.makespan();
				result.improved_tardiness = schedule.tardiness();
			}
		},
		{ "simulated-annealing", [](sl::Schedule& schedule, const sl::Neighborhood neighborhood, TestResult& result) {
				schedule.simulated_annealing(neighborhood, 100, 10, 100, 0.95, 1);
				result.improved_makespan = schedule.makespan();
				result.improved_tardiness = schedule.tardiness();
			}
		},
	};
	
public:
	
	static std::vector<RegressionPath> sample_paths() {
		std::vector<RegressionPath> paths;
		std::filesystem::create_directories(artifact_dir);
		sample_paths_impl(samples_dir, paths);
		return paths;
	}

private:
	static void sample_paths_impl(const std::filesystem::path& path, std::vector<RegressionPath>& paths) {
		for (const auto& file : std::filesystem::directory_iterator{path}) {
			if (file.is_directory()) {
				sample_paths_impl(file.path(), paths);
			} else if (file.is_regular_file() && file.path().extension() == ".yaml") {
				paths.push_back(file.path());
			} else {
				SL_ERROR("{} is not a regular file", file.path());
			}
		}
	}
};


TEST_P(RegressionTests, RunRegression) {
	const std::filesystem::path sample_path = GetParam().path;
	const std::filesystem::path relative_path = std::filesystem::relative(sample_path, samples_dir);
	auto solver_opt = sl::load_from_file<sl::YamlSerializer>(sample_path);
	ASSERT_TRUE(solver_opt.has_value());
	sl::FlexibleFlowShop solver = std::move(solver_opt.value());
	
	// ASSERT_TRUE(neighborhoods.size() == static_cast<size_t>(sl::Neighborhood::_Count));

	toml::table results;
	for (const auto& [neighborhood, dispatch, heuristic] : std::views::cartesian_product(neighborhoods, dispatches, heuristics)) {
		TestResult result;
		sl::Schedule schedule = dispatch.func(solver, result);
		heuristic.func(schedule, neighborhood, result);

		const std::string case_name = std::format("{}-{}-{}-{}", sample_path.stem().string(), neighborhood, dispatch.name, heuristic.name);
		results.insert(case_name, toml::table{
			{ "initial-makespan", result.initial_makespan },
			{ "initial-tardiness", result.initial_tardiness },
			{ "improved-makespan", result.improved_makespan },
			{ "improved-tardiness", result.improved_tardiness },
		});
	}

	toml::table document{{"results", std::move(results)}};
	const auto artifact_path = artifact_dir / relative_path;
	{
		std::filesystem::create_directories(artifact_path.parent_path());
		std::ofstream artifact_file(artifact_path);
		ASSERT_TRUE(artifact_file.good()) << std::format("{}", artifact_path);
		artifact_file << toml::yaml_formatter{document};
	}

	const auto golden_path = golden_dir / relative_path;
	ASSERT_TRUE(std::filesystem::exists(golden_path)) << std::format("{}", golden_path);
	const YAML::Node artifact = YAML::LoadFile(artifact_path);
	const YAML::Node golden = YAML::LoadFile(golden_path);
	ASSERT_TRUE(artifact["results"]);
	ASSERT_TRUE(golden["results"]);
	EXPECT_TRUE(compare_yaml(artifact["results"], golden["results"], "results"));
}

static std::string path_to_name(const std::filesystem::path& path) {
	std::string str = path.string();
	const std::set<char> tabu = {'/', '.', '-'};
	std::ranges::replace_if(str, [&tabu](const char c){return tabu.contains(c);}, '_');
	return str;
}

void PrintTo(const RegressionPath& path, std::ostream* os) {
    *os << std::format("{}_{}", path_to_name(std::filesystem::relative(path.path, samples_dir).parent_path()), path.path.stem().string());
}

INSTANTIATE_TEST_SUITE_P(
	Samples, 
	RegressionTests, 
	testing::ValuesIn(RegressionTests::sample_paths())
);
