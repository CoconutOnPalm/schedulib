#pragma once

#include <format>

#include "macros.hpp"

namespace sl
{
	enum class ErrorCode : uint8_t
	{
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

template <typename char_T>
struct std::formatter<sl::ErrorCode, char_T> : std::formatter<std::string>
{
	auto format(const sl::ErrorCode err_code, std::format_context& ctx) const
	{
		static auto convert_to_string = [](const sl::ErrorCode err_code) -> std::string {
			switch (err_code) {
				case sl::ErrorCode::NULL_INDEX: return "NULL-INDEX";
				case sl::ErrorCode::NULL_VARIABLE: return "NULL-VAR";
				case sl::ErrorCode::DOMAIN_ERROR: return "DOMAIN-ERROR";
				case sl::ErrorCode::TARGET_EMPTY: return "TARGET-EMPTY";
				case sl::ErrorCode::BAD_CAST: return "BAD-CAST";
				case sl::ErrorCode::INVALID_FILE_EXTENSION: return "INVALID-FILE-EXTENSION";
				case sl::ErrorCode::FILE_NOT_FOUND: return "FILE-NOT-FOUND";
				case sl::ErrorCode::INPUT_ERROR: return "INPUT-ERROR";
				case sl::ErrorCode::INVALID_TYPE: return "INVALID-TYPE";
				case sl::ErrorCode::PARSE_ERROR: return "PARSE-ERROR";
			}
			SL_UNREACHABLE;
			return "";
		};
		const std::string str = convert_to_string(err_code);
		return std::formatter<std::string>::format(std::format("{}", str), ctx);
	}
};

namespace sl 
{
	class Error final
	{
	private:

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


template <typename char_T>
struct std::formatter<sl::Error, char_T> : std::formatter<std::string>
{
	auto format(const sl::Error& err, std::format_context& ctx) const
	{
		return std::formatter<std::string>::format(std::format("{}", err.debug_string()), ctx);
	}
};