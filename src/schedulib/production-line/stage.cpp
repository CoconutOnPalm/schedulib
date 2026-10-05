#include <schedulib/production-line/stage.hpp>

#include <schedulib/util/macros.hpp>


namespace sl
{
	Stage::Stage(const std::string_view name)
		: m_name(name)
	{}


    Stage::Stage(const std::string_view name, const std::span<const Machine> machines)
		: m_name(name), m_machines(machines.begin(), machines.end())
	{}	


    Stage::Stage(const std::string_view name, std::vector<Machine>&& machines)
		: m_name(name), m_machines(std::move(machines))
    {}

	const std::vector<Machine>& Stage::machines() const
	{
		return m_machines;
	}

    const Machine& Stage::machine(const size_t index) const
    {
		SL_ASSERT(index < m_machines.size());
		return m_machines.at(index);
	}

	Stage& Stage::add_machine(const std::string_view name, const double speed)
	{
		m_machines.emplace_back(name, speed);
		return *this;
	}

	Stage& Stage::add_machine(const Machine& machine)
	{
		m_machines.emplace_back(machine);
		return *this;
	} 

	Stage& Stage::add_machine(Machine&& machine)
	{
		m_machines.emplace_back(std::move(machine));
		return *this;
	} 
	

    time_t Stage::machine_speed() const
    {
		// we want throughput to be job-independent
		// so we calculate it as weighted sum of machines and their speed
		time_t t = 0;
		for (const Machine& machine : m_machines) {
			t += machine.speed();
		}

		return t;
	}


    time_t Stage::avg_machine_speed() const
    {
		if (machine_count() == 0) {
			return 0;
		}

        // avarage machine speed
		time_t avg = 0;
		// TODO: convert to better precision avg
		for (const Machine& machine : m_machines) {
			avg += machine.speed();
		}
		return avg / static_cast<time_t>(m_machines.size());
	}

} // namespace sl