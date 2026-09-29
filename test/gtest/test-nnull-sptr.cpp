#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <schedulib/util/not-null.hpp>

struct Foo { 
	int x{}; 
	Foo(const int _x) : x(_x) {}
	friend bool operator==(const Foo& l, const Foo& r) { return l.x == r.x; }
};

TEST(TestNNullSharedPtr, TestRejectsNullConstruction)
{
	// int* null = nullptr;
	// std::shared_ptr<int> null_sptr;
	// not valid in multithreaded context
	// EXPECT_DEATH(sl::nnull_shared_ptr sptr(null), testing::HasSubstr("ASSERTION FAILED"));
	// EXPECT_DEATH(sl::nnull_shared_ptr sptr(null_sptr), testing::HasSubstr("ASSERTION FAILED"));
	// EXPECT_DEATH(sl::nnull_shared_ptr sptr = null, testing::HasSubstr("ASSERTION FAILED"));
	// EXPECT_DEATH(sl::nnull_shared_ptr sptr = null_sptr, testing::HasSubstr("ASSERTION FAILED"));
	// EXPECT_DEATH(sl::nnull_shared_ptr sptr(std::move(null)), testing::HasSubstr("ASSERTION FAILED"));
	// EXPECT_DEATH(sl::nnull_shared_ptr sptr(std::move(null_sptr)), testing::HasSubstr("ASSERTION FAILED"));
}

TEST(TestNNullSharedPtr, TestRejectsNullOperations)
{
	// int* null = nullptr;
	// std::shared_ptr<int> null_sptr;
	// sl::nnull_shared_ptr sptr = std::make_shared<int>(69);

	// not valid in multithreaded context
	// EXPECT_DEATH(sptr.reset(null), testing::HasSubstr("ASSERTION FAILED"));
	// EXPECT_DEATH(sptr.swap(null_sptr), testing::HasSubstr("ASSERTION FAILED"));
}

TEST(TestNNullSharedPtr, TestCompares)
{
	sl::nnull_shared_ptr<int> first = std::make_shared<int>(69);
	sl::nnull_shared_ptr<int> copy = first;
	sl::nnull_shared_ptr<int> different = std::make_shared<int>(70);

	EXPECT_EQ(first, copy);
	EXPECT_NE(first, different);
}

TEST(TestNNullSharedPtr, TestAccessesValue)
{
	sl::nnull_shared_ptr<Foo> sptr = std::make_shared<Foo>(69);

	EXPECT_EQ(*sptr, Foo{69});
	EXPECT_EQ(*(sptr.get()), Foo{69});
	EXPECT_EQ(sptr->x, 69);
}

TEST(TestNNullSharedPtr, TestSharesOwnership)
{
	std::shared_ptr<Foo> original = std::make_shared<Foo>(69);
	sl::nnull_shared_ptr<Foo> sptr = original;

	original = nullptr;

	EXPECT_EQ(*sptr, Foo{69});
}