#pragma once

#include <span>

#include "stage.hpp"


namespace ffs
{
	
	class ProductionLine
	{
	private:

		std::vector<Stage> m_stages;
		size_t m_machine_count = 0;

	public:

		ProductionLine() = default;
		ProductionLine(const std::span<const Stage> stages);
		ProductionLine(std::vector<Stage>&& stages);
		~ProductionLine() = default;

		void add_stage(const Stage& stage);
		void add_stage(Stage&& stage);

		size_t stage_count() const { return m_stages.size(); }
		size_t machine_count() const { return m_machine_count; }
	};
	
} // namespace ffs
