cmake_minimum_required(VERSION 3.31)

project(ffslib)

SET(CMAKE_CXX_STANDARD 23)
SET(FLAGS -ggdb3 -fno-builtin-ffs)

file(GLOB_RECURSE FFSLIB-SRC src/ffs/*.cpp)

message("src=${FFSLIB-SRC}")

add_library(ffslib SHARED ${FFSLIB-SRC})
target_compile_options(ffslib PRIVATE ${FLAGS})
target_link_libraries(ffslib PRIVATE stdc++exp)
target_include_directories(ffslib PUBLIC include)
set_target_properties(ffslib PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)

add_executable(playground test/playground.cpp)
target_compile_options(playground PRIVATE ${FLAGS})
target_link_libraries(playground PRIVATE stdc++exp ffslib)