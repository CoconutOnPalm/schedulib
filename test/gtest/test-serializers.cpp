#include <gtest/gtest.h>
#include <yaml-cpp/yaml.h>

#include <schedulib/schedulib.hpp>

#include <array>
#include <fstream>
#include <functional>
#include <ranges>
#include <tuple>

#include "../utils.hpp"

const std::filesystem::path test_dir = std::filesystem::path{__FILE__}.parent_path();

struct SerializerInfo {
	std::string type;
	std::shared_ptr<sl::SerializerBase> serializer;
};
const static std::vector<SerializerInfo> serializers = {
	{ "yaml", std::make_shared<sl::YamlSerializer>() },
	// { "toml", std::make_shared<sl::TomlSerializer>() }, // TODO: generate .toml samples
	// { "json", std::make_shared<sl::JsonSerializer>() }, // TODO: generate .json samples
};

struct TestSample {
	std::filesystem::path file;
	std::string test_name;
	std::shared_ptr<sl::SerializerBase> serializer;
};

class SerializerTests : public testing::TestWithParam<TestSample> {
public:
	static std::vector<std::filesystem::path> sample_paths() {
		std::vector<std::filesystem::path> paths;
		sample_paths_impl(samples_dir, paths);
		return paths;
	}

private:
	static void sample_paths_impl(const std::filesystem::path& path, std::vector<std::filesystem::path>& paths) {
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

TEST_F(SerializerTests, TestSerializerPinedoExample)
{
	const std::filesystem::path example_path = samples_dir / "pinedo.yaml";
	ASSERT_TRUE(std::filesystem::exists(example_path));
	const auto solver_exp = sl::load_from_file(example_path);
	const sl::FlexibleFlowShop solver = std::move(solver_exp).value();
	ASSERT_EQ(solver.production_line().stage_count(), 3);
	ASSERT_EQ(solver.production_line().at(0).name(), "Stage 1");
	ASSERT_EQ(solver.production_line().at(0).machine(0).name(), "M1");
	EXPECT_DOUBLE_EQ(solver.production_line().at(0).machine(0).speed(), 4.0);
	ASSERT_EQ(solver.production_line().at(1).machine_count(), 2);
	EXPECT_EQ(solver.production_line().at(1).machine(0).name(), "M2");
	EXPECT_EQ(solver.production_line().at(1).machine(1).name(), "M3");
	EXPECT_DOUBLE_EQ(solver.production_line().at(1).machine(0).speed(), 1.0);
	EXPECT_DOUBLE_EQ(solver.production_line().at(1).machine(1).speed(), 1.0);
	ASSERT_EQ(solver.production_line().at(2).machine(0).name(), "M4");
	EXPECT_DOUBLE_EQ(solver.production_line().at(2).machine(0).speed(), 4.0);

	const std::array expected_inputs{
		std::tuple{"Job 0", 1.0, 30.0, 2.0, std::array{4.0, 3.0, 2.0}, 16.0},
		std::tuple{"Job 1", 5.0, 35.0, 2.0, std::array{2.0, 4.0, 2.0}, 24.0},
		std::tuple{"Job 2", 9.0, 60.0, 1.0, std::array{3.0, 1.0, 4.0}, 20.0},
		std::tuple{"Job 3", 7.0, 71.0, 2.0, std::array{1.0, 3.0, 1.0}, 32.0},
		std::tuple{"Job 4", 15.0, 27.0, 2.0, std::array{4.0, 1.0, 2.0}, 28.0},
		std::tuple{"Job 5", 6.0, 63.0, 1.0, std::array{2.0, 3.0, 3.0}, 22.0},
	};

	ASSERT_EQ(solver.jobs().size(), expected_inputs.size());
	for (size_t i = 0; i < solver.jobs().size(); i++) {
		const auto& [name, release, due, weight, setup_times, processing_time] = expected_inputs[i];
		const sl::Job& job = solver.jobs()[i];
		EXPECT_EQ(job.name(), name);
		EXPECT_DOUBLE_EQ(job.release_date(), release);
		EXPECT_DOUBLE_EQ(job.due_date(), due);
		EXPECT_DOUBLE_EQ(job.weight(), weight);
		ASSERT_EQ(job.tasks().size(), setup_times.size());
		for (size_t stage = 0; stage < job.tasks().size(); stage++) {
			EXPECT_EQ(job.tasks()[stage].stage_index(), stage);
			EXPECT_DOUBLE_EQ(job.tasks()[stage].setup_time(), setup_times[stage]);
			EXPECT_DOUBLE_EQ(job.tasks()[stage].processing_time(), processing_time);
		}
	}
}

TEST_P(SerializerTests, SerializeSamples)
{
	const auto& [sample_file, _, serializer] = GetParam();

	SL_ASSERT(serializer);
	SL_ASSERT(std::filesystem::exists(sample_file));
	std::string sample_in = load_file(sample_file);
	const auto solver_exp = serializer->deserialize(sample_in);
	ASSERT_TRUE(solver_exp.has_value());
	const sl::FlexibleFlowShop solver = solver_exp.value();
	EXPECT_TRUE(solver.validate());
	const auto out_exp = serializer->serialize(solver);
	ASSERT_TRUE(out_exp.has_value());
	std::string sample_out = std::move(out_exp.value());
	trim(sample_in);
	trim(sample_out);
	EXPECT_EQ(sample_in, sample_out);
}

static std::vector<TestSample> test_samples() {
	return std::views::cartesian_product(SerializerTests::sample_paths(), serializers)
		| std::views::transform([](const auto tuple) -> TestSample {
			const std::filesystem::path& file = std::get<0>(tuple);
			const SerializerInfo serializer_info = std::get<1>(tuple);
			return TestSample{
				.file = file,
				.test_name = std::format("{}_{}", file.stem().string(), serializer_info.type),
				.serializer = serializer_info.serializer,
			};
		})
		| std::ranges::to<std::vector>();
}

void PrintTo(const TestSample& sample, std::ostream* os) {
    *os << sample.test_name;
}

INSTANTIATE_TEST_SUITE_P(
	Serializers,
	SerializerTests,
	testing::ValuesIn(test_samples())
);
