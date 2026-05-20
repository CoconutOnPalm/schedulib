#pragma once


#define SL_NON_FINAL

#define SL_THREADSAFE
#define SL_NOT_THREADSAFE


namespace sl::_internal
{

#ifdef NDEBUG
	constexpr bool is_debug = false;
	constexpr bool is_release = true;
#else
	constexpr bool is_debug = true;
	constexpr bool is_release = false;
#endif
	
} // namespace sl::_internal