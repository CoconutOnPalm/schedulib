#pragma once

#include "../flexible-flow-shop.hpp"

namespace sl::_internal {

	struct BPSSParams {
		double K1{};
		double K2{};
	};
	BPSSParams compute_parameters(const FlexibleFlowShop& solver, const double initial_makespan_estimate);
	
} // namespace sl::_internal
