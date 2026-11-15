#include <schedulib/serialize/json-serializer.hpp>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <nlohmann/json.hpp>
#pragma GCC diagnostic pop

#include <schedulib/util/macros.hpp>


namespace sl
{
	using nj = nlohmann::json;

	auto JsonSerializer::serialize(const ProductionLine& prod_line, const std::span<const Job>& jobs) -> std::expected<std::string, Error> const
	{
		try {
			nj environment = {
				{"stage-count", prod_line.stage_count()},
				{"job-count", jobs.size()},
				{"stages", nj::array()},
				{"jobs", nj::array()},
			};

			for (size_t i = 0; i < prod_line.stage_count(); i++) {
				const Stage& stage = prod_line.at(i);
				nj machines = nj::array();
				for (size_t j = 0; j < stage.machine_count(); j++) {
					const Machine& machine = stage.machine(j);
					machines.push_back({
						{"name", machine.name()},
						{"v", machine.speed()},
					});
				}
				environment["stages"].push_back({
					{"name", stage.name()},
					{"machines", std::move(machines)},
				});
			}

			for (const Job& job : jobs) {
				nj tasks = nj::array();
				for (const Task& task : job.tasks()) {
					tasks.push_back({
						{"stage-index", task.stage_index()},
						{"s", task.setup_time()},
						{"p", task.processing_time()},
						{"family-id", task.family_uuid()},
					});
				}
				environment["jobs"].push_back({
					{"name", job.name()},
					{"release", job.release_date()},
					{"due", job.due_date()},
					{"weight", job.weight()},
					{"tasks", std::move(tasks)},
				});
			}

			return nj{{"environment", std::move(environment)}}.dump(2);
		} catch (const nj::exception& error) {
			return std::unexpected(Error(ErrorCode::INPUT_ERROR, std::format("Could not serialize JSON document: {}", error.what())));
		}
	}

	template <typename T>
	static auto to(const nj& node, const std::string_view key, const std::string_view message) -> std::expected<T, Error> {
		const auto it = node.find(key);
		SL_QUIET_ASSERT(it != node.end(), ErrorCode::PARSE_ERROR, "{}", message);
		const auto& object = *it;
		if constexpr (std::is_floating_point_v<T> || std::is_same_v<T, std::string>) {
			return object.get<T>();
		} else if constexpr (std::is_same_v<T, nj>) {
			return object;
		}
		return std::unexpected(Error(ErrorCode::INVALID_TYPE, std::format("Invalid file structure: '{}' has unexpected type", key)));
	}

	auto JsonSerializer::deserialize(const std::string_view data) -> std::expected<FlexibleFlowShop, Error> const
	{
		try {
			const nj document = nj::parse(data);
			SL_QUIET_ASSERT(document.is_object(), ErrorCode::INVALID_TYPE, "Invalid JSON document: expected an object");
			SL_QUIET_ASSERT(document.contains("environment") && document["environment"].is_object(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'environment' not formulated");

			const nj& environment = document["environment"];
			const auto stage_count_node = to<size_t>(environment, "stage-count", "Invalid file structure: 'stage-count' not formulated");
			const auto job_count_node = to<size_t>(environment, "job-count", "Invalid file structure: 'job-count' not formulated");
			const auto stages_node = to<nj>(environment, "stages", "Invalid file structure: 'stages' not formulated");
			const auto jobs_node = to<nj>(environment, "jobs", "Invalid file structure: 'jobs' not formulated");
			SL_QUIET_ASSERT(stage_count_node.has_value(), stage_count_node.error().code(), "{}", stage_count_node.error().message());
			SL_QUIET_ASSERT(job_count_node.has_value(), job_count_node.error().code(), "{}", job_count_node.error().message());
			SL_QUIET_ASSERT(stages_node.has_value(), stages_node.error().code(), "{}", stages_node.error().message());
			SL_QUIET_ASSERT(jobs_node.has_value(), jobs_node.error().code(), "{}", jobs_node.error().message());

			const size_t stage_count = *stage_count_node;
			const size_t job_count = *job_count_node;
			const nj& stages = *stages_node;
			const nj& jobs = *jobs_node;
			SL_QUIET_ASSERT(stages.is_array(), ErrorCode::INVALID_TYPE, "Invalid file structure: 'stages' has unexpected type");
			SL_QUIET_ASSERT(jobs.is_array(), ErrorCode::INVALID_TYPE, "Invalid file structure: 'jobs' has unexpected type");
			SL_QUIET_ASSERT(stages.size() == stage_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed stage count mismatch {}/{}", stage_count, stages.size());
			SL_QUIET_ASSERT(jobs.size() == job_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed job count mismatch {}/{}", job_count, jobs.size());

			JobBuffer job_buffer(stage_count, job_count);
			for (const nj& job : jobs) {
				SL_QUIET_ASSERT(job.is_object(), ErrorCode::INVALID_TYPE, "Unexpected node type in jobs array");
				const auto name = to<std::string>(job, "name", "Invalid file structure: 'job.name' not formulated");
				const auto release = to<time_t>(job, "release", "Invalid file structure: 'job.release' not formulated");
				const auto due = to<time_t>(job, "due", "Invalid file structure: 'job.due' not formulated");
				const auto weight = to<double>(job, "weight", "Invalid file structure: 'job.weight' not formulated");
				const auto tasks_node = to<nj>(job, "tasks", "Invalid file structure: 'job.tasks' not formulated");
				SL_QUIET_ASSERT(name.has_value() && release.has_value() && due.has_value() && weight.has_value() && tasks_node.has_value(), ErrorCode::PARSE_ERROR, "Invalid file structure: incomplete job");
				const nj& tasks = *tasks_node;
				SL_QUIET_ASSERT(tasks.is_array(), ErrorCode::INVALID_TYPE, "Invalid file structure: 'job.tasks' has unexpected type");
				SL_QUIET_ASSERT(tasks.size() == stage_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed task count mismatch {}/{} for job '{}'", stage_count, tasks.size(), *name);

				std::vector<Task> task_buffer;
				task_buffer.reserve(tasks.size());
				for (const nj& task : tasks) {
					SL_QUIET_ASSERT(task.is_object(), ErrorCode::INVALID_TYPE, "Unexpected node type in job tasks array");
					const auto stage_index = to<index_t>(task, "stage-index", "Invalid file structure: 'job.tasks.stage-index' not formulated");
					const auto setup_time = to<time_t>(task, "s", "Invalid file structure: 'job.tasks.s' not formulated");
					const auto processing_time = to<time_t>(task, "p", "Invalid file structure: 'job.tasks.p' not formulated");
					const auto family_id = to<uint64_t>(task, "family-id", "Invalid file structure: 'job.tasks.family-id' not formulated");
					SL_QUIET_ASSERT(stage_index.has_value() && setup_time.has_value() && processing_time.has_value() && family_id.has_value(), ErrorCode::PARSE_ERROR, "Invalid file structure: incomplete job task");
					task_buffer.emplace_back(*stage_index, *processing_time, *setup_time, *family_id);
				}
				job_buffer.push(*name, *release, *due, std::move(task_buffer), *weight);
			}

			std::vector<Stage> stage_buffer;
			stage_buffer.reserve(stage_count);
			for (const nj& stage : stages) {
				SL_QUIET_ASSERT(stage.is_object(), ErrorCode::INVALID_TYPE, "Unexpected node type in stages array");
				const auto stage_name = to<std::string>(stage, "name", "Invalid file structure: 'stage.name' not formulated");
				const auto machines_node = to<nj>(stage, "machines", "Invalid file structure: 'stage.machines' not formulated");
				SL_QUIET_ASSERT(stage_name.has_value() && machines_node.has_value(), ErrorCode::PARSE_ERROR, "Invalid file structure: incomplete stage");

				std::vector<Machine> machine_buffer;
				const nj& machines = *machines_node;
				SL_QUIET_ASSERT(machines.is_array(), ErrorCode::INVALID_TYPE, "Invalid file structure: 'stage.machines' has unexpected type");
				machine_buffer.reserve(machines.size());
				for (const nj& machine : machines) {
					SL_QUIET_ASSERT(machine.is_object(), ErrorCode::INVALID_TYPE, "Unexpected node type in machines array");
					const auto machine_name = to<std::string>(machine, "name", "Invalid file structure: 'machine.name' not formulated");
					const auto speed = to<double>(machine, "v", "Invalid file structure: 'machine.v' not formulated");
					SL_QUIET_ASSERT(machine_name.has_value() && speed.has_value(), ErrorCode::PARSE_ERROR, "Invalid file structure: incomplete machine");
					machine_buffer.emplace_back(*machine_name, *speed);
				}
				stage_buffer.emplace_back(*stage_name, std::move(machine_buffer));
			}

			FlexibleFlowShop flexible_flow_shop(ProductionLine(std::move(stage_buffer)), std::move(job_buffer));
			SL_QUIET_ASSERT(flexible_flow_shop.validate(), ErrorCode::INPUT_ERROR, "Invalid flexible flow shop document");
			return flexible_flow_shop;
		} catch (const nj::exception& error) {
			return std::unexpected(Error(ErrorCode::PARSE_ERROR, std::format("Could not parse JSON document: {}", error.what())));
		}
	}

} // namespace sl
