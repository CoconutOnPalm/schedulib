#include <schedulib/flexible-flow-shop.hpp>

#include <filesystem>
#include <unordered_set>

#include <schedulib/util/macros.hpp>
#include <schedulib/util/misc.hpp>
#include <schedulib/serialize/extension-mapper.hpp>


namespace sl
{

	FlexibleFlowShop::FlexibleFlowShop(const ProductionLine& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(production_line))
		, m_jobs(job_buffer.jobs())
	{}

	FlexibleFlowShop::FlexibleFlowShop(ProductionLine&& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(std::move(production_line)))
		, m_jobs(job_buffer.jobs())
	{}
	
    FlexibleFlowShop::FlexibleFlowShop(const std::shared_ptr<const ProductionLine> production_line, JobBuffer&& job_buffer)
		: m_prod_line(production_line)
		, m_jobs(job_buffer.jobs())
	{}
	
	auto FlexibleFlowShop::get_bottleneck() const -> std::expected<const Stage, Error>
	{
		const auto result = get_bottleneck_index();
		if (!result) {
			return std::unexpected(result.error());
		}

		return m_prod_line->at(result.value());
	}

    void FlexibleFlowShop::dump(const std::filesystem::path& filename)
    {
		auto serializer = ExtensionMapper::serializer(filename);
		if (!serializer) {
			SL_ERROR("Could not save to file '{}'", filename);
		}
		std::ofstream ofstr(filename);
		const auto obj = serializer->serialize(*m_prod_line, *m_jobs);
		if (obj.has_value()) {
			std::println(ofstr, "{}", *obj);
		} else {
			SL_ERROR("Could not serialize {}", filename);
		}
    }

	bool FlexibleFlowShop::validate() const {
		return m_prod_line->validate() && validate_jobs();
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

	bool FlexibleFlowShop::validate_jobs() const 
	{
		bool ok = true;
		std::unordered_set<std::string> job_names;
		for (const Job& job : *m_jobs) {
			if (job_names.contains(job.name())) {
				SL_WARNING("duplicate job name '{}'", job.name());
				ok = false;
			}
			if (_internal::float_invalid(job.release_date())) {
				SL_WARNING("invalid release date = {} of job '{}'", job.release_date(), job.name());
				ok = false;
			}
			if (_internal::float_invalid(job.due_date())) {
				SL_WARNING("invalid due date = {} of job '{}'", job.due_date(), job.name());
				ok = false;
			}
			if (_internal::float_invalid(job.weight())) {
				SL_WARNING("invalid weight = {} of job '{}'", job.weight(), job.name());
				ok = false;
			}
			for (const Task& task : job.tasks()) {
				if (_internal::float_invalid(task.processing_time()) || task.processing_time() < 0) {
					SL_WARNING("invalid p = {} of task [{}] of job '{}'", task.processing_time(), task.stage_index(), job.name());
					ok = false;
				}
				if (_internal::float_invalid(task.setup_time()) || task.setup_time() < 0) {
					SL_WARNING("invalid s = {} of task [{}] of job '{}'", task.setup_time(), task.stage_index(), job.name());
					ok = false;
				}
			}
		}
		return ok;
	}

} // namespace sl