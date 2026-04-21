#include <ffs/environment/production-line/production-line.hpp>
#include <vector>

namespace ffs
{
	
	ProductionLine::ProductionLine(const std::span<const Stage> stages)
		: m_stages(stages.begin(), stages.end())
	{}

	ProductionLine::ProductionLine(std::vector<Stage>&& stages)
		: m_stages(std::move(stages))
	{}

    void ProductionLine::add_stage(const Stage& stage)
    {
		m_stages.emplace_back(stage);
		m_machine_count++;
    }

	void ProductionLine::add_stage(Stage&& stage)
	{
		m_stages.emplace_back(std::move(stage));
		m_machine_count++;
	}
	
} // namespace ffs

