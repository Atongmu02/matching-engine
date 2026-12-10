cmake_minimum_required(VERSION 3.16)
project(matching_engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17) # 语言标准为17
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 生成 compile_commands.json，方便 VS Code / clangd 智能提示
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 可选开关：是否开启 ASan + UBSan 内存与未定义行为检查
option(ENABLE_SANITIZERS "Enable AddressSanitizer and UBSan" ON)

add_library(project_warnings INTERFACE)
target_compile_options(project_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Werror
)

if(ENABLE_SANITIZERS)
    target_compile_options(project_warnings INTERFACE
        -fsanitize=address,undefined -fno-omit-frame-pointer
    )
    target_link_options(project_warnings INTERFACE
        -fsanitize=address,undefined
    )
endif()

find_package(Threads REQUIRED)

add_library(matching_core STATIC 
src/core/order_book.cpp 
src/core/matching_engine.cpp
)
target_include_directories(matching_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(matching_core PUBLIC project_warnings Threads::Threads)

include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(unit_tests 
tests/test_types.cpp 
tests/test_price_level.cpp
tests/test_order_book.cpp
tests/test_spsc_queue.cpp
tests/test_matching_engine.cpp
)
target_link_libraries(unit_tests PRIVATE matching_core GTest::gtest_main Threads::Threads)

include(GoogleTest)
gtest_discover_tests(unit_tests)

add_executable(bench_order_book benchmarks/bench_order_book.cpp)
target_link_libraries(bench_order_book PRIVATE matching_core)