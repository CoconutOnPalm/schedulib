#pragma once


#define SL_NON_FINAL

#define SL_THREADSAFE
#define SL_NOT_THREADSAFE


namespace sl::_internal {

#ifdef NDEBUG
#define SL_RELEASE_MODE
	constexpr bool is_debug = false;
	constexpr bool is_release = true;
#else
#define SL_DEBUG_MODE
	constexpr bool is_debug = true;
	constexpr bool is_release = false;
#endif
	
} // namespace sl::_internal
