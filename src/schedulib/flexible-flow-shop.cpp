#include <schedulib/flexible-flow-shop.hpp>

#include <filesystem>

#include <schedulib/util/macros.hpp>
#include <schedulib/serialize/extension-mapper.hpp>


namespace sl
{

	FlexibleFlowShop::FlexibleFlowShop(const ProductionLine& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(production_line))
		, m_jobs(job_buffer.jobs())
	{
		validate_stages();
		warn_on_empty_input(); 
	}

	FlexibleFlowShop::FlexibleFlowShop(ProductionLine&& production_line, JobBuffer&& job_buffer)
		: m_prod_line(std::make_shared<ProductionLine>(std::move(production_line)))
		, m_jobs(job_buffer.jobs())
	{
		validate_stages();
		warn_on_empty_input(); 
	}
	
    FlexibleFlowShop::FlexibleFlowShop(const std::shared_ptr<const ProductionLine> production_line, JobBuffer&& job_buffer)
		: m_prod_line(production_line)
		, m_jobs(job_buffer.jobs())
	{
		validate_stages();
		warn_on_empty_input(); 
	}
	
	auto FlexibleFlowShop::get_bottleneck() const -> std::expected<const Stage, Error>
	{
		const auto result = get_bottleneck_index();
		if (!result) {
			return std::unexpected(result.error());
		}

		return m_prod_line->at(result.value());
	}

    void FlexibleFlowShop::dump(std::filesystem::path&& filename)
    {
		auto serializer = ExtensionMapper::serializer(filename);
		if (!serializer) {
			SL_ERROR("Could not save to file '{}'", filename.string());
		}
		std::ofstream ofstr(std::move(filename));
		ofstr << serializer->serialize(*m_prod_line, *m_jobs).value_or("");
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

	void FlexibleFlowShop::validate_stages() const 
	{
		for (const auto& stage : m_prod_line->stages()) {
			if (stage.machine_count() == 0) {
				SL_ERROR("No machines present at stage '{}'.", stage.name());
			}
		}
	}

} // namespace sl