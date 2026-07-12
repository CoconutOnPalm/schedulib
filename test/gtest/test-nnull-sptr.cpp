#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <schedulib/util/not-null.hpp>

struct Foo { 
	int x{}; 
	Foo(const int _x) : x(_x) {}
	friend bool operator==(const Foo& l, const Foo& r) { return l.x == r.x; }
};

class TestNNullSharedPtr : public testing::Test {};

TEST_F(TestNNullSharedPtr, SetupTest)
{
	int* null = nullptr;
	std::shared_ptr<int> null_sptr;
	EXPECT_DEATH(sl::nnull_shared_ptr sptr(null), testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_DEATH(sl::nnull_shared_ptr sptr(null_sptr), testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_DEATH(sl::nnull_shared_ptr sptr = null, testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_DEATH(sl::nnull_shared_ptr sptr = null_sptr, testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_DEATH(sl::nnull_shared_ptr sptr(std::move(null)), testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_DEATH(sl::nnull_shared_ptr sptr(std::move(null_sptr)), testing::HasSubstr("ASSERTION FAILED"));
}

TEST_F(TestNNullSharedPtr, FuncTest)
{
	int* null = nullptr;
	std::shared_ptr<int> null_sptr;
	sl::nnull_shared_ptr sptr = std::make_shared<int>(69);
	EXPECT_DEATH(sptr.reset(null), testing::HasSubstr("ASSERTION FAILED"));
	EXPECT_DEATH(sptr.swap(null_sptr), testing::HasSubstr("ASSERTION FAILED"));

	std::shared_ptr<Foo> to_be_null = std::make_shared<Foo>(69);
	sl::nnull_shared_ptr sptr2 = to_be_null;
	EXPECT_EQ(*sptr2, Foo{69});
	EXPECT_EQ(*(sptr2.get()), Foo{69});
	EXPECT_EQ(sptr2->x, 69);
	to_be_null = nullptr;
	EXPECT_EQ(*sptr2, Foo{69});
	EXPECT_EQ(*(sptr2.get()), Foo{69});
	EXPECT_EQ(sptr2->x, 69);
}