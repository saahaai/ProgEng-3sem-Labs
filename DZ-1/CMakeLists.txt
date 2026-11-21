cmake_minimum_required(VERSION 3.16)
project(PROGRAMENGENIRING LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_executable(dz1
        main.cpp
        tests/Tests.cpp
        tests/unq_ptr/UnqPtrTests.cpp
        tests/shrd_ptr/ShrdPtrTests.cpp
        tests/weak_ptr/WeakPtrTests.cpp
        tests/dynamic_array/DynamicArrayTests.cpp
        tests/memory_span/MemorySpanTests.cpp
        tests/memory_span/MsPtrTests.cpp
        tests/exceptions/ExceptionSafetyTests.cpp
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(dz1 PRIVATE -Wall -Wextra -Wpedantic)

    if(ENABLE_SANITIZERS)
        target_compile_options(
                dz1 PRIVATE
                -fsanitize=address,undefined
                -fno-omit-frame-pointer
        )

        target_link_options(
                dz1 PRIVATE
                -fsanitize=address,undefined
        )
    endif()
endif()

enable_testing()
add_test(NAME functional_tests COMMAND dz1 --tests)


