cmake_minimum_required(VERSION 3.10)
project(MarketDataFeedHandler)

set(CMAKE_CXX_STANDARD 17)

include_directories(include src/common)

# Common
add_library(common 
    src/common/cache.cpp
    src/common/memory_pool.cpp
    src/common/latency_tracker.cpp
)

# Server
add_executable(server 
    src/server/exchange_simulator.cpp
    src/server/tick_generator.cpp
    src/server/client_manager.cpp
)
target_link_libraries(server common pthread)

# Client
add_executable(client 
    src/client/feed_handler.cpp
    src/client/socket.cpp
    src/client/parser.cpp
    src/client/visualizer.cpp
)
target_link_libraries(client common pthread)

# Benchmarks
add_executable(benchmarks 
    benchmarks/benchmark_main.cpp
    src/client/parser.cpp
)
target_link_libraries(benchmarks common pthread)

# Tests
add_executable(run_tests 
    tests/test_main.cpp
    tests/test_framework.cpp
    tests/parser_tests.cpp
    tests/cache_tests.cpp
    src/client/parser.cpp
)
target_link_libraries(run_tests common pthread)
