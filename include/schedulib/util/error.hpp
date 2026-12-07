#pragma once

#include <format>

#include "macros.hpp"

namespace sl {
	enum class ErrorCode : uint8_t {
		NULL_INDEX,
		NULL_VARIABLE,
		DOMAIN_ERROR,
		TARGET_EMPTY,
		BAD_CAST,
		INVALID_FILE_EXTENSION,
		FILE_NOT_FOUND,
		INPUT_ERROR,
		INVALID_TYPE,
		PARSE_ERROR,
	};
} // namespace sl

template <>
struct std::formatter<sl::ErrorCode> : std::formatter<std::string> {
	template <typename OutItT>
	auto format(const sl::ErrorCode& err_code, std::basic_format_context<OutItT, char>& ctx) const {
		switch (err_code) {
		case sl::ErrorCode::NULL_INDEX: return std::format_to(ctx.out(), "NULL-INDEX");
		case sl::ErrorCode::NULL_VARIABLE: return std::format_to(ctx.out(), "NULL-VAR");
		case sl::ErrorCode::DOMAIN_ERROR: return std::format_to(ctx.out(), "DOMAIN-ERROR");
		case sl::ErrorCode::TARGET_EMPTY: return std::format_to(ctx.out(), "TARGET-EMPTY");
		case sl::ErrorCode::BAD_CAST: return std::format_to(ctx.out(), "BAD-CAST");
		case sl::ErrorCode::INVALID_FILE_EXTENSION: return std::format_to(ctx.out(), "INVALID-FILE-EXTENSION");
		case sl::ErrorCode::FILE_NOT_FOUND: return std::format_to(ctx.out(), "FILE-NOT-FOUND");
		case sl::ErrorCode::INPUT_ERROR: return std::format_to(ctx.out(), "INPUT-ERROR");
		case sl::ErrorCode::INVALID_TYPE: return std::format_to(ctx.out(), "INVALID-TYPE");
		case sl::ErrorCode::PARSE_ERROR: return std::format_to(ctx.out(), "PARSE-ERROR");
		}
		SL_UNREACHABLE;
		return std::format_to(ctx.out(), "make the compiler happy");
	}
};

namespace sl  {
	class Error final {
		const ErrorCode m_code;
		const std::string m_message;

	public:

		Error(const ErrorCode error_code, const std::string_view message = "")
			: m_code(error_code), m_message(message)
		{}
		~Error() = default;

		inline ErrorCode code() const { return m_code; }
		inline std::string message() const { return m_message; }

		inline std::string debug_string() const {
			return std::format("({}) {}", code(), message());
		}
	};
	
} // namespace sl

template <>
struct std::formatter<sl::Error> : std::formatter<std::string> {
	template <typename OutItT>
	auto format(const sl::Error& err, std::basic_format_context<OutItT, char>& ctx) const {
		return std::format_to(ctx.out(), "{}", err.debug_string());
	}
};
