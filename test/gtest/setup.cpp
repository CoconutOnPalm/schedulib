#include <gtest/gtest.h>

#include <schedulib/util/options.hpp>

class Setup : testing::Environment {
public:
	void SetUp() override {
		sl::options::max_threads = 1;
	}
};
