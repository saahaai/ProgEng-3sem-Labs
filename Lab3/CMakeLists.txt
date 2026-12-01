cmake_minimum_required(VERSION 3.16)

project(Lab3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE HEADERS CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/core/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/seq/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/smrt_ptrs/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/errors/*.h"
)

add_executable(Lab3
        main.cpp
        ${HEADERS}
)