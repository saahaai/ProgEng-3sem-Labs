cmake_minimum_required(VERSION 3.16)
project(LAB1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(avl_console
    app/main.cpp
    app/Console.cpp
)
target_include_directories(avl_console PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/app"
)

target_compile_definitions(avl_console PRIVATE LAB1_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

add_executable(avl_tests
    tests/test_main.cpp
    tests/test_basic.cpp
    tests/test_functional.cpp
    tests/test_subtrees_merge.cpp
    tests/test_serialization.cpp
    tests/test_threading.cpp
    tests/test_types.cpp
    tests/test_key_value_iterators.cpp
)
target_include_directories(avl_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests"
)

enable_testing()
add_test(NAME avl_tests COMMAND avl_tests)
