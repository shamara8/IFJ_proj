cmake_minimum_required(VERSION 3.14)
project(TESTS C CXX)
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG  v.1.14.0
)
FetchContent_MakeAvailable(googletest)
add_library(Scanner scanner.c)
add_executable(run_tests test.scanner.cpp)
target_link_libraries(run_test Scanner GTest::gtest_main)