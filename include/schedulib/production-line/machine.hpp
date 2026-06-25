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
		const float m_speed {1.f};

	public:

		Machine(const std::string_view name);
		Machine(const std::string_view name, const float speed);
		Machine(const Machine& other) = default;
		Machine(Machine&& moved) = default;
		~Machine() = default;

		inline std::string name() const { return m_name; }
		inline float speed() const { return m_speed; }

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