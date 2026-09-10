#pragma once

#include <expected>

#include <toml++/toml.hpp>

#include "../flexible-flow-shop.hpp"

namespace sl
{
	class SerializerBase
	{
	public:

		virtual auto serialize(const ProductionLine& prod_line, const std::span<const Job>& jobs) -> std::expected<std::string, Error> const = 0;
		virtual auto deserialize(const std::string_view data) -> std::expected<FlexibleFlowShop, Error> const = 0;
	};
	
} // namespace sl
