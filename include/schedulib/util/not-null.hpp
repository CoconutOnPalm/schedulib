#pragma once

#include <memory>

#include "macros.hpp"
#include "macro-flags.hpp"

namespace sl
{
#ifdef SL_DEBUG

	/**
	 * @brief Debug-only std::shared_ptr wrapper that forbids the pointer from being null.
	 */
	template <typename T>
	class nnull_shared_ptr : public std::shared_ptr<T>
	{
	public:

		nnull_shared_ptr(std::nullptr_t*) = delete;
		nnull_shared_ptr& operator=(std::nullptr_t*) = delete;

		nnull_shared_ptr(T* ptr) : std::shared_ptr<T>(ptr) { SL_ASSERT(ptr); }
		nnull_shared_ptr(const std::shared_ptr<T>& ptr) : std::shared_ptr<T>(ptr) { SL_ASSERT(ptr); }
		nnull_shared_ptr(const nnull_shared_ptr& ptr) : std::shared_ptr<T>(ptr) { SL_ASSERT(ptr); }
		nnull_shared_ptr(std::shared_ptr<T>&& ptr) : std::shared_ptr<T>(std::move(ptr)) { SL_ASSERT(std::shared_ptr<T>::get()); } 
		nnull_shared_ptr(nnull_shared_ptr&& ptr) : std::shared_ptr<T>(std::move(ptr)) { SL_ASSERT(std::shared_ptr<T>::get()); }

		nnull_shared_ptr& operator=(const std::shared_ptr<T>& ptr)
		{
			std::shared_ptr<T>::operator=(ptr);
			return *this;
		}
		nnull_shared_ptr& operator=(const nnull_shared_ptr& ptr)
		{
			std::shared_ptr<T>::operator=(ptr);
			return *this;
		}

		inline T* get() const
		{
			SL_ASSERT(std::shared_ptr<T>::get());
			return std::shared_ptr<T>::get();
		}

		inline T& operator*() const 
		{ 
			SL_ASSERT(std::shared_ptr<T>::get());
			return std::shared_ptr<T>::operator*(); 
		}

		inline T* operator->() const 
		{ 
			SL_ASSERT(std::shared_ptr<T>::get());
			return std::shared_ptr<T>::get();
		}

		void reset() = delete;
		void reset(std::nullptr_t) = delete;
		void reset(T* ptr)
		{
			SL_ASSERT(ptr);
			std::shared_ptr<T>::reset(ptr);
		}

		void swap(std::shared_ptr<T>& other)
		{
			SL_ASSERT(other);
			std::shared_ptr<T>::swap(other);
		}
		void swap(nnull_shared_ptr& other)
		{
			SL_ASSERT(other);
			std::shared_ptr<T>::swap(other);
		}
	};

#else

	template <typename T>
	class nnull_shared_ptr : public std::shared_ptr<T> {};

#endif
	
} // namespace sl
