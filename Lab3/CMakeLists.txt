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

add_library(lab3_benchmarks STATIC benchmarks/Benchmarks.cpp)
target_include_directories(lab3_benchmarks PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/benchmarks")

add_executable(lab3_memory_probe benchmarks/MemoryProbe.cpp)
if(UNIX)
    add_executable(lab3_bench benchmarks/main.cpp)
    target_link_libraries(lab3_bench PRIVATE lab3_benchmarks)
    target_compile_definitions(lab3_bench PRIVATE LAB3_MEMORY_PROBE_PATH="$<TARGET_FILE:lab3_memory_probe>")
    add_dependencies(lab3_bench lab3_memory_probe)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(benchmark_tests benchmarks/BenchmarksTests.cpp)
    target_link_libraries(benchmark_tests PRIVATE lab3_benchmarks)
    add_test(NAME benchmarks.methodology COMMAND benchmark_tests)
    add_test(NAME benchmarks.memory_counter COMMAND lab3_memory_probe --self-test)
    add_executable(graph_tests tests/graph_tests.cpp)
    add_executable(algorithm_tests tests/algorithm_tests.cpp)
    add_executable(timeout_tests tests/timeout_tests.cpp)
    add_executable(priority_queue_tests tests/priority_queue_tests.cpp)
    add_executable(graph_reference_tests tests/graph_reference_tests.cpp)
    target_compile_options(Lab3 PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(graph_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(algorithm_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(timeout_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(priority_queue_tests PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(graph_reference_tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME priority_queue COMMAND priority_queue_tests)
    add_test(NAME graph.integration COMMAND graph_reference_tests integration)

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
        add_test(NAME "graph.${storage}.direct_node_guard"
                 COMMAND graph_tests "${storage}" directed direct_node_guard)
        foreach(scenario example conflict_free all_pairs invalid large_values generation reference large_generated)
            add_test(NAME "timeout.${storage}.${scenario}" COMMAND timeout_tests "${storage}" "${scenario}")
        endforeach()
        foreach(mode directed undirected)
            add_test(NAME "algorithm.${storage}.${mode}.reference" COMMAND graph_reference_tests "${storage}" "${mode}")
            foreach(algorithm bfs dfs topological connected strongly_connected dijkstra prim coloring generation)
                add_test(NAME "algorithm.${storage}.${mode}.${algorithm}"
                         COMMAND algorithm_tests "${storage}" "${mode}" "${algorithm}")
            endforeach()
            foreach(scenario basics membership lifetime traversals payload allocation
                             partial_remove reentrant_add reentrant_remove random_edits)
                set(test_name "graph.${storage}.${mode}.${scenario}")
                add_test(NAME "${test_name}" COMMAND graph_tests "${storage}" "${mode}" "${scenario}")
                set_tests_properties("${test_name}" PROPERTIES SKIP_RETURN_CODE 77)
            endforeach()
        endforeach()
    endforeach()
endif()

option(LAB3_BUILD_GUI "Build GraphLab when Qt 6 Widgets is available" ON)
if(LAB3_BUILD_GUI)
    find_package(Qt6 6.4 QUIET COMPONENTS Widgets)
    if(Qt6Widgets_FOUND)
        add_library(graphlab_widgets OBJECT app/Document.cpp app/Canvas.cpp
                       app/Workspace.cpp app/GraphWorkspace.cpp app/TimeoutWorkspace.cpp app/BenchPage.cpp)
        target_compile_definitions(graphlab_widgets PUBLIC QT_NO_KEYWORDS)
        target_link_libraries(graphlab_widgets PUBLIC Qt6::Widgets lab3_benchmarks)
        add_executable(GraphLab app/main.cpp)
        target_link_libraries(GraphLab PRIVATE graphlab_widgets)
        target_compile_options(graphlab_widgets PRIVATE -Wall -Wextra -Wpedantic)
        add_dependencies(GraphLab lab3_memory_probe)
        file(GLOB examples CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" app/examples/*.json)
        file(GLOB archives CONFIGURE_DEPENDS RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" benchmarks/results/*/*.csv)
        qt_add_resources(GraphLab graphlab_data PREFIX "/" FILES ${examples} ${archives})
        if(BUILD_TESTING)
            find_package(Qt6 QUIET COMPONENTS Test)
            if(TARGET Qt6::Test)
                add_executable(graphlab_gui_tests app/tests/GuiSmoke.cpp)
                target_link_libraries(graphlab_gui_tests PRIVATE graphlab_widgets Qt6::Test)
                add_dependencies(graphlab_gui_tests lab3_memory_probe)
                qt_add_resources(graphlab_gui_tests gui_test_data PREFIX "/" FILES ${examples} ${archives})
                add_test(NAME graphlab.gui COMMAND graphlab_gui_tests)
                set_tests_properties(graphlab.gui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 180)
            endif()
        endif()
    endif()
endif()
