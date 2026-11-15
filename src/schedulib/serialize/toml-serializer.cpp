#include <schedulib/serialize/toml-serializer.hpp>


namespace sl
{
	auto TomlSerializer::serialize(const ProductionLine& prod_line, const std::span<const Job>& jobs) -> std::expected<std::string, Error> const 
	{
		toml::array t_stages;
		for (size_t i = 0; i < prod_line.stage_count(); i++) {
			const Stage& stage = prod_line.at(i);
			toml::table t_stage;
			t_stage.insert("name", stage.name());
			toml::array t_machines;
			for (size_t j = 0; j < stage.machine_count(); j++) {
				const Machine& m = stage.machine(j);
				toml::table t_m = toml::table{
					{"name", m.name()},
					{"v", m.speed()},
				};
				t_machines.push_back(std::move(t_m));
			}
			t_stage.insert("machines", std::move(t_machines));
			t_stages.push_back(std::move(t_stage));
		}
		toml::array t_jobs;
		for (size_t i = 0; i < jobs.size(); i++) {
			const Job& job = jobs[i];
			toml::array t_tasks;
			for (const Task& task : job.tasks()) {
				t_tasks.push_back(toml::table{
					{ "stage-index", static_cast<int64_t>(task.stage_index()) },
					{ "s", task.setup_time() },
					{ "p", task.processing_time() },
					{ "family-id", static_cast<int64_t>(task.family_uuid()) },
				});
			}
			toml::table t_job = toml::table{
				{ "name", job.name() },
				{ "release", job.release_date() },
				{ "due", job.due_date() },
				{ "weight", job.weight() },
				{ "tasks", std::move(t_tasks) },
			};
			t_job.insert("tasks", std::move(t_tasks));
			t_jobs.push_back(std::move(t_job));
		}
		toml::table t_env = toml::table{
			{ "stage-count", static_cast<int64_t>(prod_line.stage_count()) },
			{ "job-count", static_cast<int64_t>(jobs.size()) },
			{ "stages", std::move(t_stages) },
			{ "jobs", std::move(t_jobs) },
		};
		std::ostringstream osstream;
		osstream << toml::toml_formatter{t_env};
		return osstream.str();
	}

	auto TomlSerializer::deserialize(const std::string_view data) -> std::expected<FlexibleFlowShop, Error> const
	{
		const static auto to_string = [](const toml::node_type node_type) -> std::string {
			// toml::node_type only has operator<< overloaded
			std::ostringstream osstream;
			osstream << node_type;
			return osstream.str();
		};

		try {
			const auto parsed = toml::parse(data);
			const toml::table* environment = parsed.get_as<toml::table>("environment");
			SL_QUIET_ASSERT(environment != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'environment' not formulated");

			const auto* stage_count_node = environment->get_as<int64_t>("stage-count");
			const auto* job_count_node = environment->get_as<int64_t>("job-count");
			const toml::array* stages_node = environment->get_as<toml::array>("stages");
			const toml::array* jobs_node = environment->get_as<toml::array>("jobs");
			SL_QUIET_ASSERT(stage_count_node != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'stage-count' not formulated");
			SL_QUIET_ASSERT(job_count_node != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job-count' not formulated");
			SL_QUIET_ASSERT(stages_node != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'stages' not formulated");
			SL_QUIET_ASSERT(jobs_node != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'jobs' not formulated");

			const size_t stage_count = static_cast<size_t>(stage_count_node->get());
			const size_t job_count = static_cast<size_t>(job_count_node->get());
			const toml::array& stages = *stages_node;
			const toml::array& jobs = *jobs_node;
			SL_QUIET_ASSERT(stages.size() == stage_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed stage count mismatch {}/{}", stage_count, stages.size());
			SL_QUIET_ASSERT(jobs.size() == job_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed job count mismatch {}/{}", job_count, jobs.size());

			JobBuffer job_buffer(stage_count, job_count);
			for (const toml::node& node : jobs) {
				SL_QUIET_ASSERT(node.is_table(), ErrorCode::INVALID_TYPE, "Unexpected node type '{}' in jobs array", to_string(node.type()));
				const toml::table& job = *node.as_table();
				const auto* name = job.get_as<std::string>("name");
				const auto* release = job.get_as<double>("release");
				const auto* due = job.get_as<double>("due");
				const auto* weight = job.get_as<double>("weight");
				const toml::array* tasks_node = job.get_as<toml::array>("tasks");
				SL_QUIET_ASSERT(name != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.name' not formulated");
				SL_QUIET_ASSERT(release != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.release' not formulated");
				SL_QUIET_ASSERT(due != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.due' not formulated");
				SL_QUIET_ASSERT(weight != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.weight' not formulated");
				SL_QUIET_ASSERT(tasks_node != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks' not formulated");
				SL_QUIET_ASSERT(tasks_node->size() == stage_count, ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed task count mismatch {}/{} for job '{}'", stage_count, tasks_node->size(), name->get());

				std::vector<Task> tasks;
				tasks.reserve(tasks_node->size());
				for (const toml::node& task_node : *tasks_node) {
					SL_QUIET_ASSERT(task_node.is_table(), ErrorCode::INVALID_TYPE, "Unexpected node type '{}' in job tasks array", to_string(task_node.type()));
					const toml::table& task = *task_node.as_table();
					const auto* stage_index = task.get_as<int64_t>("stage-index");
					const auto* setup_time = task.get_as<double>("s");
					const auto* processing_time = task.get_as<double>("p");
					const auto* family_id = task.get_as<int64_t>("family-id");
					SL_QUIET_ASSERT(stage_index != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.stage-index' not formulated");
					SL_QUIET_ASSERT(setup_time != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.s' not formulated");
					SL_QUIET_ASSERT(processing_time != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.p' not formulated");
					SL_QUIET_ASSERT(family_id != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'job.tasks.family-id' not formulated");
					tasks.emplace_back(static_cast<index_t>(stage_index->get()), static_cast<time_t>(processing_time->get()), static_cast<time_t>(setup_time->get()), static_cast<uint64_t>(family_id->get()));
				}
				job_buffer.push(name->get(), static_cast<time_t>(release->get()), static_cast<time_t>(due->get()), std::move(tasks), static_cast<double>(weight->get()));
			}

			std::vector<Stage> stage_buffer;
			stage_buffer.reserve(stage_count);
			for (const toml::node& node : stages) {
				SL_QUIET_ASSERT(node.is_table(), ErrorCode::INVALID_TYPE, "Unexpected '{}' in stages array", to_string(node.type()));
				const toml::table& stage = *node.as_table();
				const auto* stage_name = stage.get_as<std::string>("name");
				const toml::array* machines_node = stage.get_as<toml::array>("machines");
				SL_QUIET_ASSERT(stage_name != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'stage.name' not formulated");
				SL_QUIET_ASSERT(machines_node != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: '{}.machines' not formulated", stage_name->get());

				std::vector<Machine> machines;
				const toml::array& machine_array = *machines_node;
				machines.reserve(machine_array.size());
				for (const toml::node& machine_node : machine_array) {
					SL_QUIET_ASSERT(machine_node.is_table(), ErrorCode::INVALID_TYPE, "Unexpected '{}' in machines array", to_string(machine_node.type()));
					const toml::table& machine = *machine_node.as_table();
					const auto* machine_name = machine.get_as<std::string>("name");
					const auto* speed = machine.get_as<double>("v");
					SL_QUIET_ASSERT(machine_name != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'machine.name' not formulated");
					SL_QUIET_ASSERT(speed != nullptr, ErrorCode::PARSE_ERROR, "Invalid file structure: 'machine.v' not formulated");
					machines.emplace_back(machine_name->get(), static_cast<double>(speed->get()));
				}
				stage_buffer.emplace_back(stage_name->get(), std::move(machines));
			}

			FlexibleFlowShop flexible_flow_shop = FlexibleFlowShop(ProductionLine(std::move(stage_buffer)), std::move(job_buffer));
			flexible_flow_shop.validate();
			return flexible_flow_shop;
		} catch (const toml::parse_error& error) {
			return std::unexpected(Error(ErrorCode::PARSE_ERROR, "failed to parse the toml file"));
		}
		SL_UNREACHABLE;
	}
	
} // namespace sl
