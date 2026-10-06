#pragma once

#include <functional>

#include "serializer-base.hpp"
#include "yaml-serializer.hpp"
#include "toml-serializer.hpp"

namespace sl
{
	template <class SerializerT> requires std::derived_from<SerializerT, SerializerBase>
	[[nodiscard("solver instance")]]
	auto load_from_file(const std::filesystem::path& path) -> std::expected<FlexibleFlowShop, Error>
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

	[[nodiscard("solver instance")]]
	inline auto load_from_file(const std::filesystem::path& path) -> std::expected<FlexibleFlowShop, Error>
	{
		const static std::map<std::string, std::function<std::expected<FlexibleFlowShop, Error>(const std::filesystem::path&)>> ext_map = {
			{ ".yaml", load_from_file<YamlSerializer> },
			{ ".yml",  load_from_file<YamlSerializer> },
			{ ".toml", load_from_file<TomlSerializer> },
			// { ".json", load_from_file<JsonSerializer> }, // TBA
		};
		const auto it = ext_map.find(path.extension().string());
		if (it == ext_map.end()) {
			return std::unexpected(Error(ErrorCode::INVALID_FILE_EXTENSION, std::format("extension not supported: '{}'", path.filename().string())));
		}
		return it->second(path);
	}

} // namespace sl
