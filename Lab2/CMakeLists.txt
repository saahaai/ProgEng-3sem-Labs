cmake_minimum_required(VERSION 3.20)
project(Lab2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Папки текущей лабораторной и готового ядра ЛР-1.
set(LAB1_CORE "${CMAKE_CURRENT_SOURCE_DIR}/../Lab1/core")

if(NOT EXISTS "${LAB1_CORE}/AVLTree.h" OR
   NOT EXISTS "${LAB1_CORE}/TreeIterators.h" OR
   NOT EXISTS "${LAB1_CORE}/UnqPtr.h")
    message(FATAL_ERROR "Не найдены заголовки AVLTree/TreeIterators/UnqPtr в ../Lab1/core")
endif()

add_executable(Lab2
    app/main.cpp
    core/DynamicArray.h
    core/LinkedList.h
    errors/exceptions.h
    "${LAB1_CORE}/AVLTree.h"
    "${LAB1_CORE}/TreeIterators.h"
    "${LAB1_CORE}/UnqPtr.h"
)

target_include_directories(Lab2 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/errors"
    "${LAB1_CORE}"
)
