#pragma once

#include <string>
#include <print>
#include "../../global.hpp"


namespace ffs
{
	
	struct Machine
	{
		const std::string name {};
		const float speed {1.f};

		Machine(const std::string_view name) : name(name), speed(1.f) { std::println("machine constructed"); }
		Machine(const std::string_view name, const float speed) : name(name), speed(speed) {}
		Machine(const Machine& other) = default;
		Machine(Machine&& moved) = default;
		~Machine() = default;
	};
	
} // namespace ffs
