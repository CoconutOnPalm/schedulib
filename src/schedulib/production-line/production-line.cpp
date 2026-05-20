#include <schedulib/production-line/production-line.hpp>

#include <vector>

#include <schedulib/util/macros.hpp>


namespace sl
{
	
	ProductionLine::ProductionLine(const std::span<const Stage> stages)
		: m_stages(stages.begin(), stages.end())
	{
		recalculate_machine_count();
	}

	ProductionLine::ProductionLine(std::vector<Stage>&& stages)
		: m_stages(std::move(stages))
	{
		recalculate_machine_count();
	}

    void ProductionLine::add_stage(const Stage& stage)
    {
		m_machine_count += stage.machine_count();
		m_stages.emplace_back(stage);
    }

	void ProductionLine::add_stage(Stage&& stage)
	{
		m_machine_count += stage.machine_count();
		m_stages.emplace_back(std::move(stage));
	}
	

    const Stage& ProductionLine::at(const size_t stage_index) const
    {
		SL_ASSERT(stage_index < m_stages.size());
		return m_stages.at(stage_index);
	}

    void ProductionLine::recalculate_machine_count()
    {
		m_machine_count = 0;
		for (const Stage& stage : m_stages) {
			m_machine_count += stage.machine_count();
		}
	}

} // namespace sl

