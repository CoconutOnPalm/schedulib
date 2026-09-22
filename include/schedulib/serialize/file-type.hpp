#pragma once

#include <format>

namespace sl
{
	enum class FileType : uint8_t {
		YAML,
		TOML,
		JSON,

		_COUNT // keep last
	};
} // namespace sl


template <typename char_T>
struct std::formatter<sl::FileType, char_T> : std::formatter<std::string>
{
	auto format(const sl::FileType& file_type, std::format_context& ctx) const
	{
		std::string str;
		switch (file_type)
		{
		case sl::FileType::YAML:
			str = "yaml";
			break;
		case sl::FileType::TOML:
			str = "toml";
			break;
		case sl::FileType::JSON:
			str = "json";
			break;
		default:
			str = "FileType::undefined";
			break;
		}
		return std::formatter<std::string>::format(std::format("{}", str), ctx);
	}
};