#pragma once

#include <expected>
#include <map>
#include <string>
#include <filesystem>
#include <ranges>

#include <toml++/toml.hpp>

#include "../util/error.hpp"
#include "serializer-base.hpp"
#include "yaml-serializer.hpp"
#include "toml-serializer.hpp"
#include "json-serializer.hpp"
#include "file-type.hpp"

namespace sl
{

	class ExtensionMapper 
	{
	private:

		const inline static std::map<std::string, FileType> s_formatter_map = {
			{".toml", FileType::Toml},
			{".yaml", FileType::Yaml},
			{".yml",  FileType::Yaml},
			{".json", FileType::Json},
		};

		const inline static std::map<FileType, std::shared_ptr<SerializerBase>> s_serializer_map = {
			{FileType::Json, std::make_shared<JsonSerializer>()},
			{FileType::Yaml, std::make_shared<YamlSerializer>()},
			{FileType::Toml, std::make_shared<TomlSerializer>()},
		};

	public:

		static auto extension(const std::filesystem::path& path) -> std::expected<FileType, Error>;
		static std::shared_ptr<SerializerBase> serializer(const std::filesystem::path& path);

		static inline auto available() {
			return s_formatter_map | std::views::keys;
		};

	private:

	};
	
} // namespace sl
