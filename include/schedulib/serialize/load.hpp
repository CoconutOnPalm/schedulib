#pragma once

#include "serializer-base.hpp"

namespace sl
{
	template <class SerializerT> requires std::derived_from<SerializerT, SerializerBase>
	auto load_from_file(std::filesystem::path&& path) -> std::expected<FlexibleFlowShop, Error>
	{
		if (!std::filesystem::exists(path)) {
			SL_ERROR("Could not load file '{}'. Reason: file does not exist", path.string());
			return std::unexpected(Error(ErrorCode::FILE_NOT_FOUND, std::format("Could not load file '{}'", path.string())));
		}

		std::ifstream floader(path);
		if (!floader.is_open()) {
			return std::unexpected(Error(ErrorCode::PARSE_ERROR, std::format("Could not load file '{}'", path.string())));
		}
		std::stringstream isstream;
		isstream << floader.rdbuf();
		const std::string data = isstream.str();
		std::unique_ptr<SerializerBase> serializer = std::make_unique<SerializerT>();
		return serializer->deserialize(data);
	}

} // namespace sl
