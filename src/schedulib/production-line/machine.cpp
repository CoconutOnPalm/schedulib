#include <schedulib/production-line/machine.hpp>

#include <schedulib/util/macros.hpp>

namespace sl
{
	
	Machine::Machine(const std::string_view name)
		: m_name(name), m_speed(1.f)
	{}

    Machine::Machine(const std::string_view name, const float speed)
		: m_name(name), m_speed(speed)
    {
		if (speed <= 0) {
			SL_WARNING("non-positive speed v={} for machine '{}'", speed, name);
		}
	}

} // namespace sl