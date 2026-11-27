cmake_minimum_required(VERSION 3.20)
project(Lab2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(LAB2_BUILD_GUI "Собрать приложение Qt 6 Widgets" ON)
option(LAB2_SANITIZERS "Включить AddressSanitizer и UndefinedBehaviorSanitizer" OFF)
include(CTest)

set(LAB1_CORE "${CMAKE_CURRENT_SOURCE_DIR}/../Lab1/core")
foreach(header AVLTree.h TreeIterators.h UnqPtr.h)
    if(NOT EXISTS "${LAB1_CORE}/${header}")
        message(FATAL_ERROR "Не найден ${LAB1_CORE}/${header}")
    endif()
endforeach()

add_library(lab2_core INTERFACE)
target_include_directories(lab2_core INTERFACE core errors "${LAB1_CORE}")
if(LAB2_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "Для LAB2_SANITIZERS нужен GCC или Clang")
    endif()
    target_compile_options(lab2_core INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(lab2_core INTERFACE -fsanitize=address,undefined)
endif()

add_library(lab2_experiments STATIC benchmarks/Experiments.cpp)
target_link_libraries(lab2_experiments PUBLIC lab2_core)
target_include_directories(lab2_experiments PUBLIC benchmarks)
add_executable(lab2_benchmarks benchmarks/main.cpp)
target_link_libraries(lab2_benchmarks PRIVATE lab2_experiments)

if(LAB2_BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Concurrent)
    qt6_add_resources(LAB2_DEMO_RESOURCES data/lab2_demo.qrc)
    add_library(lab2_widgets STATIC app/MainWindow.cpp app/BookTab.cpp app/IndexTab.cpp
                                    app/ExperimentsTab.cpp app/ResultsChart.cpp ${LAB2_DEMO_RESOURCES})
    target_include_directories(lab2_widgets PUBLIC app)
    target_compile_definitions(lab2_widgets PUBLIC QT_NO_KEYWORDS)
    target_link_libraries(lab2_widgets PUBLIC Qt6::Widgets Qt6::Concurrent lab2_experiments)
    add_executable(Lab2 app/main.cpp
            core/KMP.h
            core/Utf8.h)
    target_link_libraries(Lab2 PRIVATE lab2_widgets)
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
