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


	Stage& ProductionLine::add_stage(const std::string_view name)
	{
		m_machine_count_cached = false;
		return m_stages.emplace_back(name);
	}

	Stage& ProductionLine::add_stage(const std::string_view name, const std::span<const Machine> machines)
	{
		m_machine_count_cached = false;
		return m_stages.emplace_back(name, machines);
	}

	Stage& ProductionLine::add_stage(const std::string_view name, std::vector<Machine>&& machines)
	{
		m_machine_count_cached = false;
		return m_stages.emplace_back(name, std::move(machines));
	}

    Stage& ProductionLine::add_stage(const Stage& stage)
    {
		m_machine_count_cached = false;
		return m_stages.emplace_back(stage);
    }

	Stage& ProductionLine::add_stage(Stage&& stage)
	{
		m_machine_count_cached = false;
		return m_stages.emplace_back(std::move(stage));
	}
	
	size_t ProductionLine::machine_count() const 
	{
		recalculate_machine_count();
		return m_machine_count;
	}

    const Stage& ProductionLine::at(const size_t stage_index) const
    {
		SL_ASSERT(stage_index < m_stages.size());
		return m_stages.at(stage_index);
	}

    void ProductionLine::recalculate_machine_count() const
    {
		if (m_machine_count_cached) [[likely]] { return; }
		m_machine_count = 0;
		for (const Stage& stage : m_stages) {
			m_machine_count += stage.machine_count();
		}
		m_machine_count_cached = true;
	}

} // namespace sl

