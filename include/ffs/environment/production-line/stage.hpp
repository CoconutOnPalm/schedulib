#pragma once

#include <vector>
#include <span>

#include "machine.hpp"


namespace ffs
{
	
	class Stage
	{
	public:
	
		const std::string name {};

	private:

		std::vector<Machine> m_machines;
	
	public:

		Stage(const std::string_view name);
		Stage(const std::string_view name, const std::span<const Machine> machines);
		~Stage() = default;

		const std::vector<Machine>& machines() const;

		void add(const Machine& machine);
		void add(Machine&& machine);

	};
	
} // namespace ffs
