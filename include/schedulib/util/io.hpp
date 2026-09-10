#pragma once

#include <expected>
#include <map>
#include <string>
#include <filesystem>
#include <ranges>

#include <toml++/toml.hpp>

#include "error.hpp"

namespace sl
{
	enum class FileType {
		YAML,
		TOML,
		JSON,

		_COUNT // keep last
	};

	class FileExtension 
	{
	private:

		const inline static std::map<std::string, FileType> s_formatter_map = {
			{".toml", FileType::TOML},
			{".yaml", FileType::YAML},
			{".yml",  FileType::YAML},
			{".json", FileType::JSON},
		};

	public:

		static auto extension(const std::filesystem::path& path) -> std::expected<FileType, Error>;

		static inline auto available() {
			return s_formatter_map | std::views::keys;
		};

	private:

	};
	
} // namespace sl
