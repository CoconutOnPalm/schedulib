#pragma once

#include <span>

#include "stage.hpp"
#include "../util/macro-flags.hpp"


namespace sl
{
	
	class ProductionLine
	{
	private:

		size_t m_machine_count {0};
		std::vector<Stage> m_stages;

	public:

		ProductionLine() = default;
		ProductionLine(const std::span<const Stage> stages);
		ProductionLine(std::vector<Stage>&& stages);
		ProductionLine(const ProductionLine&) = default;
		ProductionLine(ProductionLine&&) = default;
		~ProductionLine() = default;

		template <typename... Args>
		void add_stage(Args&&... args) requires std::constructible_from<Stage, Args...> {
			Stage new_stage(std::forward<Args>(args)...);
			m_machine_count += new_stage.machine_count();
			m_stages.emplace_back(std::move(new_stage));
		}
		void add_stage(const Stage& stage);
		void add_stage(Stage&& stage);

		size_t stage_count() const { return m_stages.size(); }
		size_t machine_count() const { return m_machine_count; }

		const Stage& at(const size_t stage_index) const;
		const Stage& operator[](const size_t stage_index) const { return at(stage_index); }

		const std::vector<Stage>& stages() const { return m_stages; }



		
	private:

		void recalculate_machine_count();

	public: // operators
		
		friend bool operator==(const ProductionLine& left, const ProductionLine& right) { return left.m_stages == right.m_stages && left.m_machine_count == right.m_machine_count; }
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