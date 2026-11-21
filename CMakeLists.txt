cmake_minimum_required(VERSION 3.14)

project(Chess)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(Threads REQUIRED)

include(FetchContent)

# Fetch GoogleTest
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)

# Prevent overriding the parent project's compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

# Fetch latest argparse
FetchContent_Declare(
    argparse
    GIT_REPOSITORY https://github.com/p-ranav/argparse.git
)
FetchContent_MakeAvailable(argparse googletest)

# Utilities submodule
add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/utility EXCLUDE_FROM_ALL)

enable_testing()

# Add flags to support the heavy use of constexpr (GNU compiler only)
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    SET(CXX_CUSTOM_COMPILE_FLAGS "-fconstexpr-ops-limit=1000000000")
    SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${CXX_CUSTOM_COMPILE_FLAGS}")
endif()

# -----------------------------------------------------------------------------

add_library(core STATIC
    src/command_dispatcher.cc
    src/data_buffer.cc
    src/debug.cc
    src/engine.cc
    src/evaluate.cc
    src/file_stream.cc
    src/interactive.cc
    src/logger.cc
    src/null_stream_channel.cc
    src/position.cc
    src/stdio_channel.cc
    src/stream_channel.cc
    src/uci.cc
    src/util.cc
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/include
)

target_link_libraries(core
    bitops
    superstring
)

# -----------------------------------------------------------------------------

add_executable(engine
    src/engine_main.cc
)

target_include_directories(engine PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/include
)

target_link_libraries(engine
    argparse
    core
    Threads::Threads
)

# -----------------------------------------------------------------------------

add_executable(chess-ut
    test/data_tables_ut.cc
    test/logger_ut.cc
    test/main.cc
    test/movegen_ut.cc
    test/position_ut.cc
    test/static_exchange_ut.cc
    test/stdio_channel_ut.cc
    test/stream_channel_ut.cc
)

target_link_libraries(chess-ut
    core
    GTest::gmock_main
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(chess-ut)

# -----------------------------------------------------------------------------

add_executable(perft
    src/perft.cc
)

target_link_libraries(perft
    argparse
    core
    Threads::Threads
)
