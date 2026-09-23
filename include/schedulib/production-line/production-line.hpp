#pragma once

#include <span>

#include "stage.hpp"
#include "../util/macro-flags.hpp"


namespace sl
{
	class ProductionLine
	{
	private:

	std::vector<Stage> m_stages;
	mutable size_t m_machine_count {0};
	mutable bool m_machine_count_cached {false};

	public:

		ProductionLine() = default;
		ProductionLine(const std::span<const Stage> stages);
		ProductionLine(std::vector<Stage>&& stages);
		ProductionLine(const ProductionLine&) = default;
		ProductionLine(ProductionLine&&) = default;
		~ProductionLine() = default;

		Stage& add_stage(const std::string_view name);
		Stage& add_stage(const std::string_view name, const std::span<const Machine> machines);
		Stage& add_stage(const std::string_view name, std::vector<Machine>&& machines);
		Stage& add_stage(const Stage& stage);
		Stage& add_stage(Stage&& stage);

		size_t stage_count() const { return m_stages.size(); }
		size_t machine_count() const;

		const Stage& at(const size_t stage_index) const;
		const Stage& operator[](const size_t stage_index) const { return at(stage_index); }

		const std::vector<Stage>& stages() const { return m_stages; }

		bool validate() const;
		
	private:

		void recalculate_machine_count() const;

	public: // operators
		
		friend bool operator==(const ProductionLine& left, const ProductionLine& right) 
		{ 
			left.recalculate_machine_count(); right.recalculate_machine_count();
			return left.m_stages == right.m_stages && left.m_machine_count == right.m_machine_count; 
		}
		friend bool operator!=(const ProductionLine& left, const ProductionLine& right) { return !(left == right); }
		
	};
	
} // namespace sl



template <typename char_T>
struct std::formatter<sl::ProductionLine, char_T> : std::formatter<std::string>
{
	auto format(const sl::ProductionLine& prod_line, std::format_context& ctx) const
	{
		std::string stages_str = "[";
		for (size_t i = 0; i < prod_line.stage_count(); i++) {
			if (i >= sl::_internal::max_elem_display_count) {
				stages_str += std::format("and {} more ...", prod_line.stage_count() - sl::_internal::max_elem_display_count);
				break;
			}

			stages_str += std::format("{}, ", prod_line.at(i));
		}

		if (stages_str.ends_with(", ")) {
			stages_str.pop_back();
			stages_str.pop_back();
		}

		stages_str += "]";
		return std::formatter<std::string>::format(std::format("ProductionLine{{#machines={}, stages={}}}", prod_line.machine_count(), stages_str), ctx);
	}
};