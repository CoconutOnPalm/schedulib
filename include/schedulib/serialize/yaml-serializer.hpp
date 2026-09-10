#pragma once

#include <filesystem>

#include "serializer-base.hpp"

namespace sl
{
	class YamlSerializer : public SerializerBase
	{
	public:

		virtual auto serialize(const ProductionLine& prod_line, const std::span<const Job>& jobs) -> std::expected<std::string, Error> const override;
		virtual auto deserialize(const std::string_view data) -> std::expected<FlexibleFlowShop, Error> const override;
	};
	
} // namespace sl
