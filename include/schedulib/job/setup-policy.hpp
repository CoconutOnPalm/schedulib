#pragma once

#include <concepts>
#include <cmath>

#include "../global.hpp"

namespace sl::setup_policy
{
	
	/**
	 * @brief Setup policy class base. You an make your own by deriving from this one and 
	 */
	struct SetupPolicyBase
	{
		virtual ~SetupPolicyBase() = default;

		/**
		 * @brief Triggered when previous job and this job are from different families
		 */
		virtual time_t on_default(const time_t prev_s, const time_t this_s) const = 0;
		
		/**
		 * @brief Triggered when both previous and this job are from the same job family
		 */
		virtual time_t on_same_family(const time_t prev_s, const time_t this_s) const = 0;

		/**
		 * @brief Triggered then job has on predecessor (it is the first one on this machine)
		 */
		virtual time_t on_first(const time_t this_s) const = 0;

		std::unique_ptr<SetupPolicyBase> clone() const { return std::unique_ptr<SetupPolicyBase>(clone_impl()); }

	protected:

		// needed for Job copy constructor
		virtual SetupPolicyBase* clone_impl() const = 0;
	};

	/**
	 * @brief Use this macro to automatically generate all _impl methods for your setup policy class
	 * @example For policy MyPolicy: `SL_SETUP_POLICY_GEN(MyPolicy)
	 */
	#define SL_SETUP_POLICY_GEN(type) \
		type* clone_impl() const override { return new type(*this); }


	template <typename Policy_T>
	concept IsSetupPolicy = requires (Policy_T policy) {
		{ policy.on_default(0.0, 0.0) } -> std::convertible_to<time_t>;
		{ policy.on_same_family(0.0, 0.0) } -> std::convertible_to<time_t>;
		{ policy.on_first(0.0) } -> std::convertible_to<time_t>;
		{ policy.clone() } -> std::same_as<std::unique_ptr<SetupPolicyBase>>;
	};

	
	/**
	 * @brief Default setup policy: this_s on default, 0 otherwise.
	 */
	struct Default : SetupPolicyBase
	{
		time_t on_default(const time_t prev_s, const time_t this_s) const override { return this_s; }
		time_t on_same_family(const time_t prev_s, const time_t this_s) const override { return static_cast<time_t>(0.0); }
		time_t on_first(const time_t this_s) const override { return static_cast<time_t>(0.0); }
	
	protected:
		SL_SETUP_POLICY_GEN(Default)
	};

	/**
	 * @brief Setup policy taken from M.L.Pinedo "Scheduling. Theory, Algorithms and Systems" (IV ed)
	 */
	struct Pinedo : SetupPolicyBase
	{
		time_t on_default(const time_t prev_s, const time_t this_s) const override { return std::abs(prev_s - this_s); }
		time_t on_same_family(const time_t prev_s, const time_t this_s) const override { return static_cast<time_t>(0.0); }
		time_t on_first(const time_t this_s) const override { return static_cast<time_t>(0.0); }
	
	protected:
		SL_SETUP_POLICY_GEN(Pinedo)
	};


	static_assert(IsSetupPolicy<Default>, "Default setup policy does not match the setup policy trait");
	static_assert(IsSetupPolicy<Pinedo>, "Pinedo setup policy does not match the setup policy trait");
	
} // namespace sl::setup_policy
