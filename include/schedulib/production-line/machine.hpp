#pragma once

#include <string>
#include <print>
#include "../global.hpp"


namespace sl
{
	
	struct Machine
	{
		const std::string name {};
		const float speed {1.f};

		Machine(const std::string_view name);
		Machine(const std::string_view name, const float speed);
		Machine(const Machine& other) = default;
		Machine(Machine&& moved) = default;
		~Machine() = default;

		friend bool operator==(const Machine& left, const Machine& right) { return left.name == right.name && left.speed == right.speed; }
		friend bool operator!=(const Machine& left, const Machine& right) { return !(left == right); }
	};
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::Machine, char_T> : std::formatter<std::string>
{
	auto format(const sl::Machine& machine, std::format_context& ctx) const
	{
		return std::formatter<std::string>::format(std::format("Machine{{name='{}', v={}}}", machine.name, machine.speed), ctx);
	}
};