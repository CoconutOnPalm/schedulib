#pragma once

#include <cmath>
#include <concepts>
#include <filesystem>
#include <ranges>
#include <algorithm>

#include "../global.hpp"
#include "logger.hpp"

namespace sl {
	namespace _internal {
		template <std::ranges::range RangeT>
		void uniquify(RangeT& range) {
			std::ranges::stable_sort(range);
			const auto [first, last] = std::ranges::unique(range);
			range.erase(first, last);
		}

		// Source - https://stackoverflow.com/a/253874
		// Posted by mch, modified by community. See post 'Timeline' for change history
		// Retrieved 2026-05-28, License - CC BY-SA 3.0
		template <std::floating_point T>
		bool float_equal(const T a, const T b, const T eps) {
			return std::abs(a - b) <= (std::abs(a) < std::abs(b) ? std::abs(b) : std::abs(a) * eps);
		}

		template <std::floating_point T>
		bool float_invalid(const T x) {
			return std::isnan(x) || std::isinf(x);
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

		inline uint64_t hash_task_family(const std::string_view family_name)
		{
			return !family_name.empty()
				? std::hash<std::string_view>{}(family_name)
				: _internal::null_index; // null index explicitly on empty
		}

		template <std::floating_point T>
		struct Normalized {
			T a {0.5};
			T b {0.5};

			Normalized(const T _a, const T _b) {
				if (!_internal::float_equal(_a + _b, 1.0, std::numeric_limits<double>::epsilon())) {
					if (_a < 0.0 || _b < 0.0 || (_a == 0.0 && _b == 0.0)) {
						_internal::GlobalLogger::warning("Invalid normalized input a={}, b={}, defaulting to {{0.5, 0.5}}", _a, _b);
					} else {
						const double max = std::max(_a, _b);
						a = _a / max;
						b = _b / max;
					}
				} else {
					a = _a;
					b = _b;
				}
			}
		};

		class TargetCost {
			const double m_initial_twt{std::numeric_limits<double>::max()};
			const double m_initial_cmax{std::numeric_limits<double>::max()};
			const Normalized<double> m_weights;

		public:
			TargetCost(const double initial_twt, const double initial_cmax, Normalized<double>&& improvement_weights)
				: m_initial_twt{initial_twt}, m_initial_cmax{initial_cmax}, m_weights{std::move(improvement_weights)} {
			}
			~TargetCost() = default;

			double cost(const double twt, const double cmax) const {
				double relative_twt = 0, relative_cmax = 0;
				if (m_initial_twt > 0) {
					relative_twt = (twt - m_initial_twt) / m_initial_twt;
				}
				if (m_initial_cmax > 0) {
					relative_cmax = (cmax - m_initial_cmax) / m_initial_cmax;
				}
				return relative_twt * m_weights.a + relative_cmax * m_weights.b;
			}

			double operator()(const double twt, const double cmax) const {
				return cost(twt, cmax);
			}
		};

	} // namespace _internal

} // namespace sl

template <typename char_T>
struct std::formatter<std::filesystem::path, char_T> : std::formatter<std::string> {
	auto format(const std::filesystem::path& path, std::format_context& ctx) const {
		return std::formatter<std::string>::format(std::filesystem::relative(path).string(), ctx);
	}
};
