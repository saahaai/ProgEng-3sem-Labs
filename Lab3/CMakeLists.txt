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

include(CTest)
if(BUILD_TESTING)
    add_executable(graph_tests tests/graph_tests.cpp)
    add_executable(algorithm_tests tests/algorithm_tests.cpp)
    target_compile_options(Lab3 PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(graph_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(algorithm_tests PRIVATE -Wall -Wextra -Wpedantic)

    foreach(header Graph Node Edge)
        set(source "${CMAKE_CURRENT_BINARY_DIR}/check_${header}.cpp")
        file(GENERATE OUTPUT "${source}" CONTENT "#include \"core/${header}.h\"\n")
        list(APPEND header_checks "${source}")
    endforeach()
    add_library(graph_header_checks OBJECT ${header_checks})
    target_include_directories(graph_header_checks PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_options(graph_header_checks PRIVATE -Wall -Wextra -Wpedantic)
    add_dependencies(graph_tests graph_header_checks)

    foreach(storage array list)
        foreach(mode directed undirected)
            foreach(algorithm bfs dfs topological connected strongly_connected)
                add_test(NAME "algorithm.${storage}.${mode}.${algorithm}"
                         COMMAND algorithm_tests "${storage}" "${mode}" "${algorithm}")
            endforeach()
            foreach(scenario basics membership lifetime traversals payload allocation
                             partial_remove reentrant_add reentrant_remove direct_node_guard)
                set(test_name "graph.${storage}.${mode}.${scenario}")
                add_test(NAME "${test_name}" COMMAND graph_tests "${storage}" "${mode}" "${scenario}")
                set_tests_properties("${test_name}" PROPERTIES SKIP_RETURN_CODE 77)
            endforeach()
        endforeach()
    endforeach()
endif()
