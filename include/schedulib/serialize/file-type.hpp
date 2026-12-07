#pragma once

#include <format>

namespace sl {
	enum class FileType : uint8_t {
		Yaml,
		Toml,
		Json,

		_Count // keep last
	};
} // namespace sl


template <>
struct std::formatter<sl::FileType> : std::formatter<std::string> {
	template <typename OutItT>
	auto format(const sl::FileType& file_type, std::basic_format_context<OutItT, char>& ctx) const {
		switch (file_type) {
		case sl::FileType::Yaml: return std::format_to(ctx.out(), "Yaml");
		case sl::FileType::Toml: return std::format_to(ctx.out(), "Toml");
		case sl::FileType::Json: return std::format_to(ctx.out(), "Json");
		case sl::FileType::_Count: return std::format_to(ctx.out(), "{}", static_cast<uint8_t>(sl::FileType::_Count));
		}
		return std::format_to(ctx.out(), "{}", file_type);
	}
};
