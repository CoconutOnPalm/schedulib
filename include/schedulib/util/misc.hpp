#pragma once

#include <cmath>
#include <concepts>


namespace sl::_internal
{
	// Source - https://stackoverflow.com/a/253874
	// Posted by mch, modified by community. See post 'Timeline' for change history
	// Retrieved 2026-05-28, License - CC BY-SA 3.0
	template <typename T> requires std::is_floating_point_v<T>
	bool float_equal(const T a, const T b, const T eps)
	{
		return std::abs(a - b) <= (std::abs(a) < std::abs(b) ? std::abs(b) : std::abs(a) * eps);
	}

	template <typename T> requires std::is_trivially_copy_assignable_v<T>
	class Restorer
	{
	private: 
		
		T& m_ref;
		const T m_saved;

	public: 

		Restorer(T& var) : m_ref(var), m_saved(var) {}
		~Restorer() { m_ref = m_saved; }
		
		Restorer(const Restorer& ) = delete;
		Restorer& operator=(const Restorer& ) = delete;
	};

} // namespace sl::_internal
