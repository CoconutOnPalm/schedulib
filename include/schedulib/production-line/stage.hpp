#pragma once

#include <vector>
#include <span>

#include "machine.hpp"


namespace sl
{
	
	class Stage
	{
	private:
		
		const std::string m_name {};
		std::vector<Machine> m_machines;
	
	public:

		Stage(const std::string_view name);
		Stage(const std::string_view name, const std::span<const Machine> machines);
		Stage(const std::string_view name, std::vector<Machine>&& machines);
		Stage(const Stage&) = default;
		Stage(Stage&&) = default;
		~Stage() = default;

		inline std::string name() const { return m_name; }

		const std::vector<Machine>& machines() const;
		const Machine& machine(const size_t index) const;
		size_t machine_count() const { return m_machines.size(); }

		template <typename... Args>
		void add_machine(Args&&... args) requires std::constructible_from<Machine, Args...> {
			m_machines.emplace_back(std::forward<Args>(args)...);
		}
		void add_machine(const Machine& machine);
		void add_machine(Machine&& machine);

		time_t machine_speed() const;
		time_t avg_machine_speed() const;

		friend bool operator==(const Stage& left, const Stage& right) { return left.name() == right.name() && left.m_machines == right.m_machines; }
		friend bool operator!=(const Stage& left, const Stage& right) { return !(left == right); }
	};
	
} // namespace sl


template <typename char_T>
struct std::formatter<sl::Stage, char_T> : std::formatter<std::string>
{
	auto format(const sl::Stage& stage, std::format_context& ctx) const
	{
		std::string machines_str = "[";
		for (size_t i = 0; i < stage.machine_count(); i++) {
			if (i >= sl::_internal::max_elem_display_count) {
				machines_str += std::format("and {} more ...", stage.machine_count() - sl::_internal::max_elem_display_count);
				break;
			}

			machines_str += std::format("{}, ", stage.machine(i));
		}

		if (machines_str.ends_with(", ")) {
			machines_str.pop_back();
			machines_str.pop_back();
		}

		machines_str += "]";

		return std::formatter<std::string>::format(std::format("Stage{{name='{}', machines={}}}", stage.name(), machines_str), ctx);
	}
};