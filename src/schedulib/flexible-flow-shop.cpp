#include <schedulib/flexible-flow-shop.hpp>

#include <filesystem>

#include <schedulib/util/macros.hpp>
#include <schedulib/util/io.hpp>


namespace sl
{

	FlexibleFlowShop::FlexibleFlowShop(const ProductionLine& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(production_line))
		, m_jobs(std::make_shared<std::vector<Job>>(std::move(job_buffer.jobs())))
	{ warn_on_empty_input(); }

	FlexibleFlowShop::FlexibleFlowShop(ProductionLine&& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(std::move(production_line)))
		, m_jobs(std::make_shared<std::vector<Job>>(std::move(job_buffer.jobs())))
	{ warn_on_empty_input(); }

    FlexibleFlowShop::FlexibleFlowShop(const std::shared_ptr<const ProductionLine> production_line, JobBuffer&& job_buffer)
		: m_prod_line(production_line)
		, m_jobs(std::make_shared<std::vector<Job>>(std::move(job_buffer.jobs())))
	{ warn_on_empty_input(); }

	auto FlexibleFlowShop::get_bottleneck() const -> std::expected<const Stage, Error>
	{
		const auto result = get_bottleneck_index();
		if (!result) {
			return std::unexpected(result.error());
		}

		return m_prod_line->at(result.value());
	}

    const ProductionLine& FlexibleFlowShop::production_line() const
    {
		return *m_prod_line;
	}

	auto FlexibleFlowShop::get_bottleneck_index() const -> std::expected<index_t, Error>
	{
		SL_SOFT_ASSERT(!m_jobs->empty(), ErrorCode::TARGET_EMPTY, "no jobs registered");
		SL_SOFT_ASSERT(!m_prod_line->stages().empty(), ErrorCode::TARGET_EMPTY, "no stage registered");
		time_t max_p = 0;
		index_t max_p_stage = 0;
		const std::vector<Stage>& stages = m_prod_line->stages();
		for (size_t i = 0; i < stages.size(); i++) {
			const Stage& stage = stages[i];

			time_t processing_time = 0;
			for (const Job& job : *m_jobs) {
				processing_time += job[i].processing_time();
			}

			const time_t total_processing_time = processing_time / stage.avg_machine_speed();

			if (total_processing_time >= max_p) {
				max_p = total_processing_time;
				max_p_stage = i;
			}
		}

		return max_p_stage;
	}

	void FlexibleFlowShop::warn_on_empty_input() const 
	{
		if (m_prod_line->stages().empty()) {
			SL_WARNING("Flexible flow shop: empty production line");
		} 
		if (m_jobs->empty()) {
			SL_WARNING("Flexible flow shop: No jobs provided");
		}
	}

	// #define SL_NODE_DECLARE_ARRAY(varname, src_node, type, name) \
	// 	auto _ptr_##varname = src_node.as_array(); \
	// 	if (!_ptr_##varname){ errors.emplace_back(ErrorCode::INVALID_FILE_STRUCTURE, std::format("Invalid file format: '{}' not formulated", name)); } \
	// 	type varname = *_ptr_##varname;
	
	// #define SL_NODE_DECLARE_TABLE(varname, src_node, type, name) \
	// 	auto _ptr_##varname = src_node.as_table(); \
	// 	if (!_ptr_##varname){ errors.emplace_back(ErrorCode::INVALID_FILE_STRUCTURE, std::format("Invalid file format: '{}' not formulated", name)); } \
	// 	type varname = *_ptr_##varname;

	// #define SL_NODE_DECLARE_VALUE(varname, src_node, type, name) \
	// 	auto _ptr_##varname = src_node.as<type>(); \
	// 	if (!_ptr_##varname){ errors.emplace_back(ErrorCode::INVALID_FILE_STRUCTURE, std::format("Invalid file format: '{}' not formulated", name)); } \
	// 	type varname = _ptr_##varname->get();

	// auto load_from_file(const std::string_view path) -> std::expected<FlexibleFlowShop, Error>
	// {
	// 	std::filesystem::path file(path);
	// 	if (!std::filesystem::exists(file)) {
	// 		SL_ERROR("Could not load file '{}'. Reason: file does not exist", file.string());
	// 		return std::unexpected(Error(ErrorCode::FILE_NOT_FOUND, std::format("Could not load file '{}'", file.string())));
	// 	}
	// 	auto extension = FileExtension::extension(file);
	// 	if (!extension.has_value()) {
	// 		SL_ERROR("Could not load file '{}'. Reason: invalid extension '{}'", file.string(), file.extension().string());
	// 		return std::unexpected(Error(ErrorCode::INVALID_FILE_EXTENSION, std::format("Could not load file '{}'", file.string())));
	// 	}

	// 	std::vector<Error> errors;

	// 	toml::table tree = toml::parse_file(file.string());
		
	// 	SL_NODE_DECLARE_TABLE(env, tree["environment"], toml::table, "environment");
	// 	SL_NODE_DECLARE_VALUE(job_count, env["job-count"], int64_t, "job-count");
	// 	SL_NODE_DECLARE_ARRAY(jobs, env["jobs"], toml::array, "job-count");
	// 	SL_NODE_DECLARE_VALUE(stage_count, env["stage-count"], int64_t, "stage-count");
	// 	SL_NODE_DECLARE_ARRAY(stages, env["stages"], toml::array, "stages");

	// 	JobBuffer job_buffer(stage_count, job_count);
	// 	for (auto& itr : jobs) {
	// 		if (!itr.is_table()) {
	// 			std::ostringstream sstream; sstream << itr.type();
	// 			errors.emplace_back(ErrorCode::INVALID_TYPE, std::format("Unexpected '{}' in stages array", sstream.str()));
	// 			break;
	// 		}
	// 		toml::table elem = *itr.as_table();
	// 		SL_NODE_DECLARE_VALUE(name, elem["name"], std::string, "job.name");
	// 		SL_NODE_DECLARE_VALUE(r, elem["release"], double, std::format("'{}'.release", name));
	// 		SL_NODE_DECLARE_VALUE(d, elem["due"], double, std::format("'{}'.due", name));
	// 		SL_NODE_DECLARE_VALUE(w, elem["weight"], double, std::format("'{}'.weight", name));
	// 		job_buffer.push(name, r, d, w);
	// 	}

	// 	std::vector<Stage> stage_buffer;
	// 	stage_buffer.reserve(stage_count);
	// 	for (auto&& itr : stages) {
	// 		if (!itr.is_table()) {
	// 			std::ostringstream sstream; sstream << itr.type();
	// 			errors.emplace_back(ErrorCode::INVALID_TYPE, std::format("Unexpected '{}' in stages array", sstream.str()));
	// 			break;
	// 		}
	// 		toml::table elem = *itr.as_table();
	// 		SL_NODE_DECLARE_VALUE(name, elem["name"], std::string, "stage.name");
	// 		SL_NODE_DECLARE_ARRAY(machines, elem["machines"], toml::array, std::format("'{}'.machines", name));
	// 		std::vector<Machine> machines_buffer;
	// 		machines_buffer.reserve(machines.size());
	// 		for (auto&& itr : machines) {
	// 			if (!itr.is_table()) {
	// 				std::ostringstream sstream; sstream << itr.type();
	// 				errors.emplace_back(ErrorCode::INVALID_TYPE, std::format("Unexpected '{}' in stages array", sstream.str()));
	// 			}
	// 			toml::table elem = *itr.as_table();
	// 			SL_NODE_DECLARE_VALUE(name, elem["name"], std::string, "stage.machine.name");
	// 			SL_NODE_DECLARE_VALUE(speed, elem["v"], double, "stage.machine.v");
	// 			machines_buffer.emplace_back(name, speed);
	// 		}
	// 		stage_buffer.emplace_back(name, machines_buffer);
	// 	}

	// 	if (!errors.empty()) {
	// 		if constexpr (sl::_internal::is_debug) {
	// 			SL_ERROR("Could not load solver environment from '{}'", path);
	// 			for (const Error& error : errors) {
	// 				std::println(stderr, "  [{}]: {}", error.code(), error.message());
	// 			}
	// 		}
	// 		return std::unexpected(Error(ErrorCode::INVALID_FILE_STRUCTURE, std::format("Could not load solver environment from '{}'", path)));
	// 	}

	// 	SL_RETURN_ON_ERROR(job_buffer.jobs().size() == static_cast<uint64_t>(job_count), ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed job count mismatch {}/{}", job_count, job_buffer.jobs().size());
	// 	SL_RETURN_ON_ERROR(stage_buffer.size() == static_cast<uint64_t>(stage_count), ErrorCode::INPUT_ERROR, "Invalid file structure: expected/parsed stage count mismatch {}/{}", stage_count, stage_buffer.size());

	// 	ProductionLine production_line(std::move(stage_buffer));
	// 	return FlexibleFlowShop(std::move(production_line), std::move(job_buffer));
	// }
	

} // namespace sl