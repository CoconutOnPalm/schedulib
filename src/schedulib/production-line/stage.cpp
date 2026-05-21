#include <schedulib/production-line/stage.hpp>

namespace sl
{
	Stage::Stage(const std::string_view name)
		: name(name)
	{}


    Stage::Stage(const std::string_view name, const std::span<const Machine> machines)
		: name(name), m_machines(machines.begin(), machines.end())
	{}	


    Stage::Stage(const std::string_view name, std::vector<Machine>&& machines)
		: name(name), m_machines(std::move(machines))
    {}

	const std::vector<Machine>& Stage::machines() const
	{
		return m_machines;
	}


	void Stage::add_machine(const Machine& machine)
	{
		m_machines.emplace_back(machine);
	} 

	void Stage::add_machine(Machine&& machine)
	{
		m_machines.emplace_back(std::move(machine));
	} 
	
} // namespace sl