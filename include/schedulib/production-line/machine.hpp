#pragma once

#include <string>
#include <print>
#include "../global.hpp"


namespace sl
{
	
	class Machine
	{
	private:

		const std::string m_name {};
		const double m_speed {1.0};

	public:

		Machine(const std::string_view name, const double speed = 1.0);
		Machine(const Machine& other) = default;
		Machine(Machine&& moved) = default;
		~Machine() = default;

		inline std::string name() const { return m_name; }
		inline double speed() const { return m_speed; }

		friend bool operator==(const Machine& left, const Machine& right) { return left.m_name == right.m_name && left.m_speed == right.m_speed; }
		friend bool operator!=(const Machine& left, const Machine& right) { return !(left == right); }
	};
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::Machine, char_T> : std::formatter<std::string>
{
	auto format(const sl::Machine& machine, std::format_context& ctx) const
	{
		return std::formatter<std::string>::format(std::format("Machine{{name='{}', v={}}}", machine.name(), machine.speed()), ctx);
	}
};