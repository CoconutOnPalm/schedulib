#include <schedulib/serialize/yaml-serializer.hpp>

#include <yaml-cpp/yaml.h>

#include <schedulib/util/macros.hpp>


namespace sl
{

	auto YamlSerializer::serialize(const ProductionLine& prod_line, const std::span<const Job>& jobs) -> std::expected<std::string, Error> const 
	{
		try {
			YAML::Node environment;
			environment["stage-count"] = prod_line.stage_count();
			environment["job-count"] = jobs.size();

			YAML::Node stages(YAML::NodeType::Sequence);
			for (size_t i = 0; i < prod_line.stage_count(); i++) {
				const Stage& stage = prod_line.at(i);
				YAML::Node yaml_stage;
				yaml_stage["name"] = stage.name();

				YAML::Node machines(YAML::NodeType::Sequence);
				for (size_t j = 0; j < stage.machine_count(); j++) {
					const Machine& machine = stage.machine(j);
					YAML::Node yaml_machine;
					yaml_machine["name"] = machine.name();
					yaml_machine["v"] = machine.speed();
					machines.push_back(std::move(yaml_machine));
				}
				 yaml_stage["machines"] = std::move(machines);
				stages.push_back(std::move(yaml_stage));
			}
			environment["stages"] = std::move(stages);

			YAML::Node yaml_jobs(YAML::NodeType::Sequence);
			for (const Job& job : jobs) {
				YAML::Node yaml_job;
				yaml_job["name"] = job.name();
				yaml_job["release"] = job.release_date();
				yaml_job["due"] = job.due_date();
				yaml_job["weight"] = job.weight();
				YAML::Node tasks(YAML::NodeType::Sequence);
				for (const Task& task : job.tasks()) {
					YAML::Node yaml_task;
					yaml_task["stage-index"] = task.stage_index();
					yaml_task["s"] = task.setup_time();
					yaml_task["p"] = task.processing_time();
					yaml_task["family-id"] = task.family_uuid();
					tasks.push_back(std::move(yaml_task));
				}
				yaml_job["tasks"] = std::move(tasks);
				yaml_jobs.push_back(std::move(yaml_job));
			}
			environment["jobs"] = std::move(yaml_jobs);

			YAML::Node document;
			document["environment"] = std::move(environment);
			YAML::Emitter emitter;
			emitter << document;
			SL_QUIET_ASSERT(emitter.good(), ErrorCode::INPUT_ERROR, "Could not serialize YAML document: {}", emitter.GetLastError());
			return std::string(emitter.c_str());
		} catch (const YAML::Exception& error) {
			return std::unexpected(Error(ErrorCode::INPUT_ERROR, std::format("Could not serialize YAML document: {}", error.what())));
		}
	}

	auto YamlSerializer::deserialize(const std::string_view path) -> std::expected<FlexibleFlowShop, Error> const
	{
		try {
			const YAML::Node document = YAML::Load(std::string(path));
			const YAML::Node environment = document["environment"];
			SL_QUIET_ASSERT(environment && environment.IsMap(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'environment' not formulated");

			const YAML::Node stage_count_node = environment["stage-count"];
			const YAML::Node job_count_node = environment["job-count"];
			const YAML::Node stages = environment["stages"];
			const YAML::Node jobs = environment["jobs"];
			SL_QUIET_ASSERT(stage_count_node && stage_count_node.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'stage-count' not formulated");
			SL_QUIET_ASSERT(job_count_node && job_count_node.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job-count' not formulated");
			SL_QUIET_ASSERT(stages && stages.IsSequence(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'stages' not formulated");
			SL_QUIET_ASSERT(jobs && jobs.IsSequence(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'jobs' not formulated");

			const size_t stage_count = stage_count_node.as<size_t>();
			const size_t job_count = job_count_node.as<size_t>();
			SL_QUIET_ASSERT(stages.size() == stage_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed stage count mismatch {}/{}", stage_count, stages.size());
			SL_QUIET_ASSERT(jobs.size() == job_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed job count mismatch {}/{}", job_count, jobs.size());

			JobBuffer job_buffer(stage_count, job_count);
			for (const YAML::Node& job : jobs) {
				SL_QUIET_ASSERT(job && job.IsMap(), ErrorCode::INVALID_TYPE, "Unexpected node type in jobs array");
				const YAML::Node name = job["name"];
				const YAML::Node release = job["release"];
				const YAML::Node due = job["due"];
				const YAML::Node weight = job["weight"];
				const YAML::Node tasks = job["tasks"];
				SL_QUIET_ASSERT(name && name.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.name' not formulated");
				SL_QUIET_ASSERT(release && release.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.release' not formulated");
				SL_QUIET_ASSERT(due && due.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.due' not formulated");
				SL_QUIET_ASSERT(weight && weight.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.weight' not formulated");
				SL_QUIET_ASSERT(tasks && tasks.IsSequence(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks' not formulated");
				SL_QUIET_ASSERT(tasks.size() == stage_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed task count mismatch {}/{} for job '{}'", stage_count, tasks.size(), name.as<std::string>());

				std::vector<Task> task_buffer;
				task_buffer.reserve(tasks.size());
				for (const YAML::Node& task : tasks) {
					SL_QUIET_ASSERT(task && task.IsMap(), ErrorCode::INVALID_TYPE, "Unexpected node type in job tasks array");
					const YAML::Node stage_index = task["stage-index"];
					const YAML::Node setup_time = task["s"];
					const YAML::Node processing_time = task["p"];
					const YAML::Node family_id = task["family-id"];
					SL_QUIET_ASSERT(stage_index && stage_index.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.stage-index' not formulated");
					SL_QUIET_ASSERT(setup_time && setup_time.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.s' not formulated");
					SL_QUIET_ASSERT(processing_time && processing_time.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.p' not formulated");
					SL_QUIET_ASSERT(family_id && family_id.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.family-id' not formulated");
					task_buffer.emplace_back(stage_index.as<index_t>(), processing_time.as<time_t>(), setup_time.as<time_t>(), family_id.as<uint64_t>());
				}
				job_buffer.push(name.as<std::string>(), release.as<time_t>(), due.as<time_t>(), std::move(task_buffer), weight.as<double>());
			}

			std::vector<Stage> stage_buffer;
			stage_buffer.reserve(stage_count);
			for (const YAML::Node& stage : stages) {
				SL_QUIET_ASSERT(stage && stage.IsMap(), ErrorCode::INVALID_TYPE, "Unexpected node type in stages array");
				const YAML::Node stage_name = stage["name"];
				const YAML::Node machines = stage["machines"];
				SL_QUIET_ASSERT(stage_name && stage_name.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'stage.name' not formulated");
				SL_QUIET_ASSERT(machines && machines.IsSequence(), ErrorCode::PARSE_ERROR, "Invalid file structure: '{}.machines' not formulated", stage_name.as<std::string>());

				std::vector<Machine> machine_buffer;
				machine_buffer.reserve(machines.size());
				for (const YAML::Node& machine : machines) {
					SL_QUIET_ASSERT(machine && machine.IsMap(), ErrorCode::INVALID_TYPE, "Unexpected node type in machines array");
					const YAML::Node machine_name = machine["name"];
					const YAML::Node speed = machine["v"];
					SL_QUIET_ASSERT(machine_name && machine_name.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'machine.name' not formulated");
					SL_QUIET_ASSERT(speed && speed.IsScalar(), ErrorCode::PARSE_ERROR, "Invalid file structure: 'machine.v' not formulated");
					machine_buffer.emplace_back(machine_name.as<std::string>(), speed.as<double>());
				}
				stage_buffer.emplace_back(stage_name.as<std::string>(), std::move(machine_buffer));
			}

			FlexibleFlowShop flexible_flow_shop = FlexibleFlowShop(ProductionLine(std::move(stage_buffer)), std::move(job_buffer));
			flexible_flow_shop.validate();
			return flexible_flow_shop;
		} catch (const YAML::Exception& error) {
			return std::unexpected(Error(ErrorCode::PARSE_ERROR, std::format("Could not parse YAML document: {}", error.what())));
		}
	}
	
} // namespace sl
