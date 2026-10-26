#pragma once

#include <format>

namespace sl
{
	enum class FileType : uint8_t {
		Yaml,
		Toml,
		Json,

		_Count // keep last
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
		case sl::FileType::Yaml:
			str = "yaml";
			break;
		case sl::FileType::Toml:
			str = "toml";
			break;
		case sl::FileType::Json:
			str = "json";
			break;
		case sl::FileType::_Count:
			SL_UNREACHABLE;
		}
		return std::formatter<std::string>::format(std::format("{}", str), ctx);
	}
};