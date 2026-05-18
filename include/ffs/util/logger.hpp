#pragma once

#include <mutex>
#include <string_view>


namespace ffs::_internal
{
	
	class GlobalLogger
	{
	private:

		inline static std::mutex s_print_mutex;
		bool m_destroyed {false};

	public:

		static void info(const std::string_view message);
		static void warning(const std::string_view message);
		static void error(const std::string_view message);
		static void fatal(const std::string_view message);


	private:

		GlobalLogger() = default;
		~GlobalLogger();

		static GlobalLogger& get_instance();

	};
	
} // namespace ffs::_internal
