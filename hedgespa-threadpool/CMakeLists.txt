cmake_minimum_required(VERSION 3.20)
project(cpp20_thread_pool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(thread_pool src/thread_pool.cpp)
target_include_directories(thread_pool PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(thread_pool PUBLIC Threads::Threads)
target_compile_options(thread_pool PRIVATE -Wall -Wextra -Wpedantic)

add_executable(thread_pool_tests tests/thread_pool_tests.cpp)
target_link_libraries(thread_pool_tests PRIVATE thread_pool)
target_compile_options(thread_pool_tests PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_test(NAME thread_pool_tests COMMAND thread_pool_tests)
