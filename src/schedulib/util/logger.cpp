#include <schedulib/util/logger.hpp>
#include <schedulib/util/macros.hpp>

#include <print>
#include <iostream>



constexpr static const char* const CYAN = "\033[36m";		// info color
constexpr static const char* const YELLOW = "\033[33m";		// warning color
constexpr static const char* const RED = "\033[31m";		// error color
constexpr static const char* const MAGENTA = "\033[35m";	// fatal error color
constexpr static const char* const RESET = "\033[0m";		// reset


namespace sl::_internal
{
	void GlobalLogger::info(const std::string_view message)
	{
		if constexpr (is_release) {
			return;
		}
		std::lock_guard lock(s_print_mutex);
		std::println(std::cerr, "{}[INFO]{}: {}", CYAN, RESET, message);
	}

    void GlobalLogger::warning(const std::string_view message)
    {
		if constexpr (is_release) {
			return;
		}
		std::lock_guard lock(s_print_mutex);
		std::println(std::cerr, "{}[WARNING]{}: {}", YELLOW, RESET, message);
    }

    void GlobalLogger::error(const std::string_view message)
	{
		if constexpr (is_release) {
			return;
		}
		std::lock_guard lock(s_print_mutex);
		std::println(std::cerr, "{}[ERROR]{}: {}", RED, RESET, message);
    }

    void GlobalLogger::fatal(const int exit_code, const std::string_view message)
    {
		if constexpr (is_release) {
			return;
		}
		std::lock_guard lock(s_print_mutex);
		std::println(std::cerr, "{}[FATAL]{}: {}", MAGENTA, RESET, message);
		std::exit(exit_code);
    }

	
	GlobalLogger::~GlobalLogger()
	{
		m_destroyed = true;
	}
	

    GlobalLogger& GlobalLogger::get_instance()
    {
		static GlobalLogger instance;

		if (instance.m_destroyed) [[unlikely]] {
			new (&instance) GlobalLogger;
		}

		return instance;
	}


} // namespace sl::_internal
