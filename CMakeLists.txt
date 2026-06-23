cmake_minimum_required(VERSION 3.14)
project(OrderbookBenchmark)

# Use modern C++
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Automatically download Google Benchmark
include(FetchContent)
FetchContent_Declare(
  googlebenchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG v1.8.3
)
# Disable benchmark's internal tests so it builds instantly
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googlebenchmark)

# 2. Build your benchmark executable
# NOTE: If you have an Orderbook.cpp or Order.cpp file, add them right next to benchmark.cpp below!
add_executable(bm benchmark.cpp) 

# 3. Link Google Benchmark to your executable
target_link_libraries(bm PRIVATE benchmark::benchmark benchmark::benchmark_main)