cmake_minimum_required(VERSION 3.20)
project(ir_terrain_mesh LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(IR_BUILD_TESTS "Build standalone C++ unit tests" ON)
option(IR_BUILD_GDEXT "Build Godot 4.8 GDExtension shared library (requires godot-cpp)" OFF)
set(GODOT_CPP_DIR "" CACHE PATH "Path to godot-cpp 10.0.1-stable checkout")

if(IR_BUILD_TESTS)
    add_executable(test_terrain_mesh test/test_terrain_mesh.cpp)
    target_include_directories(test_terrain_mesh PRIVATE include)
    if(MSVC)
        target_compile_options(test_terrain_mesh PRIVATE /W4 /WX)
    else()
        target_compile_options(test_terrain_mesh PRIVATE -Wall -Wextra -Werror)
    endif()
    enable_testing()
    add_test(NAME terrain_mesh_unit COMMAND test_terrain_mesh)
endif()

if(IR_BUILD_GDEXT)
    if(NOT GODOT_CPP_DIR)
        message(FATAL_ERROR "Set -DGODOT_CPP_DIR=<path to godot-cpp 10.0.1-stable>")
    endif()
    add_subdirectory("${GODOT_CPP_DIR}" "${CMAKE_BINARY_DIR}/godot-cpp" EXCLUDE_FROM_ALL)
    add_library(ir_terrain_mesh SHARED src/terrain_mesh_gdext.cpp)
    target_include_directories(ir_terrain_mesh PRIVATE include)
    target_link_libraries(ir_terrain_mesh PRIVATE godot-cpp)
    set_target_properties(ir_terrain_mesh PROPERTIES
        PREFIX "lib"
        OUTPUT_NAME "ir_terrain_mesh"
    )
endif()
