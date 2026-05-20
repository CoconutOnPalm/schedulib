#include <schedulib/production-line/machine.hpp>

#include <schedulib/util/macros.hpp>

namespace sl
{
	
	Machine::Machine(const std::string_view name)
		: name(name), speed(1.f)
	{}

    Machine::Machine(const std::string_view name, const float speed)
		: name(name), speed(speed)
    {
		if (speed <= 0) {
			SL_WARNING("non-positive speed v={} for machine '{}'", speed, name);
		}
	}

} // namespace sl