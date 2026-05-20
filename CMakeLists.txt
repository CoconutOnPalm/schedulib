cmake_minimum_required(VERSION 3.31)

project(schedulib)

SET(CMAKE_CXX_STANDARD 23)
SET(FLAGS -Wall -Wpedantic -ggdb3)

include(FetchContent)

FetchContent_Declare (
   googletest
   GIT_REPOSITORY https://github.com/google/googletest.git
   GIT_TAG v1.17.0
)

FetchContent_MakeAvailable(googletest)


file(GLOB_RECURSE SCHEDULIB-SRC src/schedulib/*.cpp)

add_library(schedulib SHARED ${SCHEDULIB-SRC})
target_compile_options(schedulib PRIVATE ${FLAGS})
target_link_libraries(schedulib PRIVATE stdc++exp)
target_include_directories(schedulib PUBLIC include)
set_target_properties(schedulib PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)

add_executable(playground test/playground.cpp)
target_compile_options(playground PRIVATE ${FLAGS})
target_link_libraries(playground PRIVATE stdc++exp schedulib)


enable_testing()


file(GLOB_RECURSE GTEST-SRC test/gtest/*.cpp)

add_executable(gtests ${GTEST-SRC})
target_compile_options(gtests PRIVATE ${FLAGS})
target_include_directories(gtests PRIVATE include)
target_link_libraries(gtests PRIVATE GTest::gtest_main schedulib)

include(GoogleTest)
gtest_discover_tests(gtests)