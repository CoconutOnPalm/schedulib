cmake_minimum_required(VERSION 3.31)

project(schedulib)

SET(CMAKE_CXX_STANDARD 26)
SET(FLAGS_DEBUG -Wall -Wpedantic -g)
SET(FLAGS_RELEASE -Wall -Wpedantic -O3 -DNDEBUG)

include(FetchContent)

FetchContent_Declare (
   googletest
   GIT_REPOSITORY https://github.com/google/googletest.git
   GIT_TAG v1.17.0
)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG        v3.4.0
)

FetchContent_Declare (
   yamlcpp
   GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
   GIT_TAG yaml-cpp-0.9.0
)

FetchContent_Declare (
   threadpool
   GIT_REPOSITORY https://github.com/bshoshany/thread-pool.git
   GIT_TAG v5.1.0
)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
)


FetchContent_Declare(
    nanobench
    GIT_REPOSITORY https://github.com/martinus/nanobench.git
    GIT_TAG v4.6.0
    GIT_SHALLOW TRUE
)
   
   
FetchContent_MakeAvailable(googletest tomlplusplus yamlcpp threadpool nanobench nlohmann_json)
   
add_library(threadpool INTERFACE)
target_include_directories(threadpool INTERFACE ${threadpool_SOURCE_DIR}/include)

file(GLOB_RECURSE SCHEDULIB_SRC src/schedulib/*.cpp)

# release
add_library(schedulib SHARED ${SCHEDULIB_SRC})
target_compile_options(schedulib PRIVATE ${FLAGS_RELEASE})
target_link_libraries(schedulib PUBLIC stdc++exp tomlplusplus::tomlplusplus yaml-cpp::yaml-cpp nlohmann_json::nlohmann_json threadpool)
target_include_directories(schedulib PUBLIC include)
set_target_properties(schedulib PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)

# debug
add_library(schedulib_dbg SHARED ${SCHEDULIB_SRC})
target_compile_options(schedulib_dbg PRIVATE ${FLAGS_DEBUG})
target_link_libraries(schedulib_dbg PUBLIC stdc++exp tomlplusplus::tomlplusplus yaml-cpp::yaml-cpp nlohmann_json::nlohmann_json threadpool)
target_include_directories(schedulib_dbg PUBLIC include)
set_target_properties(schedulib_dbg PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)

# playground
add_executable(playground test/playground.cpp)
target_compile_options(playground PRIVATE ${FLAGS_DEBUG})
target_link_libraries(playground PRIVATE stdc++exp schedulib_dbg tomlplusplus::tomlplusplus yaml-cpp::yaml-cpp)

# benchmarks
add_executable(benchmarks test/benchmarks/benchmark.cpp)
target_compile_options(benchmarks PRIVATE ${FLAGS_RELEASE})
target_link_libraries(benchmarks PRIVATE schedulib nanobench)

# gtests
file(GLOB_RECURSE GTEST_SRC test/gtest/*.cpp)

add_executable(gtests ${GTEST_SRC})
target_compile_options(gtests PRIVATE ${FLAGS_DEBUG})
target_include_directories(gtests PRIVATE include)
target_link_libraries(gtests PRIVATE GTest::gtest_main GTest::gmock schedulib_dbg tomlplusplus::tomlplusplus)
target_compile_definitions(gtests PRIVATE UNITTEST)

# regression tests
add_executable(regression-tests test/regression/regression-tests.cpp)
target_compile_options(regression-tests PRIVATE ${FLAGS_RELEASE})
target_link_libraries(regression-tests PRIVATE schedulib_dbg GTest::gtest_main GTest::gmock tomlplusplus::tomlplusplus)


include(GoogleTest)
gtest_discover_tests(gtests)
gtest_discover_tests(regression-tests)

# add_test (
#     NAME valgrind-gtests
#     COMMAND valgrind ${PROJECT_SOURCE_DIR}/build/gtests
# )

enable_testing()