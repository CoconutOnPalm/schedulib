#include <schedulib/production-line/production-line.hpp>

#include <vector>
#include <unordered_set>
#include <set>

#include <schedulib/util/macros.hpp>
#include <schedulib/util/misc.hpp>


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

    bool ProductionLine::validate() const
    {
		bool ok = true;
		std::unordered_set<std::string> stage_names;

		if (m_stages.empty()) {
			SL_WARNING("production line is empty");
			ok = false;
		}

        for (const auto& stage : m_stages) {
			if (stage_names.contains(stage.name())) {
				SL_WARNING("duplicate stage name: '{}'", stage.name());
				ok = false;
			} else {
				stage_names.insert(stage.name());
			}

			if (machine_count() == 0) {
				SL_WARNING("no machines present at stage '{}'", stage.name());
				ok = false;
			}

			std::set<std::string> machine_names; // smaller #, use std::set
			for (const auto& machine : stage.machines()) {
				if (machine_names.contains(machine.name())) {
					SL_WARNING("duplicate machine name: '{}'", machine.name());
					ok = false;
				} else {
					machine_names.insert(machine.name());
				}
				if (std::isnan(machine.speed()) || std::isinf(machine.speed()) || machine.speed() <= 0) {
					SL_WARNING("invalid machine speed = {}", machine.speed());
					ok = false;
				}
			}
		}
		return ok;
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

