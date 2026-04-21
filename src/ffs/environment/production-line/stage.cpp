#include <ffs/environment/production-line/stage.hpp>


namespace ffs
{
	Stage::Stage(const std::string_view name)
		: name(name)
	{}


    Stage::Stage(const std::string_view name, const std::span<const Machine> machines)
		: name(name), m_machines(machines.begin(), machines.end())
	{}	

    
	const std::vector<Machine>& Stage::machines() const
	{
		return m_machines;
	}


	void Stage::add(const Machine& machine)
	{
		m_machines.emplace_back(machine);
	} 

	void Stage::add(Machine&& machine)
	{
		m_machines.emplace_back(std::move(machine));
	} 
	
} // namespace ffs