cmake_minimum_required(VERSION 3.22)
project(infinite_realms_engine LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(IR_BUILD_DESKTOP "Build SDL2 + OpenGL 3.3 Core desktop executable" OFF)
option(IR_BUILD_TESTS "Build standalone C99 and C++ math unit tests" ON)

set(IR_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
set(IR_CORE_INCLUDE "${IR_REPO_ROOT}/core/include")
set(IR_SHADER_DIR "${IR_REPO_ROOT}/shaders")
set(IR_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(IR_EMBED_HEADER "${IR_GEN_DIR}/embedded_shaders.hpp")

find_package(Python3 COMPONENTS Interpreter REQUIRED)

file(GLOB IR_SHADER_FILES
    "${IR_SHADER_DIR}/*.vert"
    "${IR_SHADER_DIR}/*.frag"
)

add_custom_command(
    OUTPUT "${IR_EMBED_HEADER}"
    COMMAND "${Python3_EXECUTABLE}" "${IR_REPO_ROOT}/tools/embed_shaders.py"
            --shader-dir "${IR_SHADER_DIR}"
            --output "${IR_EMBED_HEADER}"
    DEPENDS ${IR_SHADER_FILES} "${IR_REPO_ROOT}/tools/embed_shaders.py"
    COMMENT "Embedding GLSL shaders into embedded_shaders.hpp"
)
add_custom_target(ir_embed_shaders DEPENDS "${IR_EMBED_HEADER}")

add_library(ir_engine_c STATIC
    c_bridge/ir_engine_c.c
)
target_include_directories(ir_engine_c PUBLIC c_bridge)
target_compile_options(ir_engine_c PRIVATE -Wall -Wextra)

if(UNIX AND NOT ANDROID)
    target_link_libraries(ir_engine_c PUBLIC m)
endif()

if(ANDROID)
    # Prebuilt Rust core shared library staged into android/app/src/main/jniLibs/<abi>/ by CI.
    set(IR_RUST_CORE_LIB "${IR_REPO_ROOT}/android/app/src/main/jniLibs/${ANDROID_ABI}/libinfinite_realms_core.so")
    add_library(infinite_realms_core SHARED IMPORTED)
    set_target_properties(infinite_realms_core PROPERTIES IMPORTED_LOCATION "${IR_RUST_CORE_LIB}")

    add_library(ir_engine SHARED
        src/ir_engine.cpp
        src/platform_android.cpp
    )
    add_dependencies(ir_engine ir_embed_shaders)
    target_include_directories(ir_engine PRIVATE
        include
        c_bridge
        "${IR_GEN_DIR}"
        "${IR_CORE_INCLUDE}"
    )
    target_compile_options(ir_engine PRIVATE -Wall -Wextra)
    target_link_options(ir_engine PRIVATE "-Wl,-z,max-page-size=16384" "-Wl,-soname,libir_engine.so")
    target_link_libraries(ir_engine PRIVATE
        ir_engine_c
        infinite_realms_core
        GLESv3
        EGL
        log
        android
        m
    )
endif()

if(IR_BUILD_DESKTOP)
    find_package(SDL2 REQUIRED)
    find_package(OpenGL REQUIRED)

    set(IR_RUST_CORE_DIR "${IR_REPO_ROOT}/core/target/release" CACHE PATH "Directory containing libinfinite_realms_core.so/.a")
    find_library(IR_RUST_CORE_LIB
        NAMES infinite_realms_core
        PATHS "${IR_RUST_CORE_DIR}" "${IR_REPO_ROOT}/core/target/debug"
        NO_DEFAULT_PATH
    )
    if(NOT IR_RUST_CORE_LIB)
        message(FATAL_ERROR "Could not find libinfinite_realms_core in ${IR_RUST_CORE_DIR}. Build core/ first with cargo build --release.")
    endif()

    add_executable(ir_engine_desktop
        src/ir_engine.cpp
        src/platform_desktop.cpp
    )
    add_dependencies(ir_engine_desktop ir_embed_shaders)
    target_include_directories(ir_engine_desktop PRIVATE
        include
        c_bridge
        "${IR_GEN_DIR}"
        "${IR_CORE_INCLUDE}"
        ${SDL2_INCLUDE_DIRS}
    )
    target_compile_options(ir_engine_desktop PRIVATE -Wall -Wextra)
    target_link_libraries(ir_engine_desktop PRIVATE
        ir_engine_c
        "${IR_RUST_CORE_LIB}"
        ${SDL2_LIBRARIES}
        OpenGL::GL
        dl
        pthread
        m
    )
    set_target_properties(ir_engine_desktop PROPERTIES
        BUILD_RPATH "${IR_RUST_CORE_DIR}"
        INSTALL_RPATH "$ORIGIN"
    )
endif()

if(IR_BUILD_TESTS AND NOT ANDROID)
    enable_testing()

    add_executable(ir_joystick_test tests/test_c_bridge.c)
    target_link_libraries(ir_joystick_test PRIVATE ir_engine_c m)
    target_compile_options(ir_joystick_test PRIVATE -Wall -Wextra)
    add_test(NAME joystick_c_bridge COMMAND ir_joystick_test)

    add_executable(ir_terrain_test terrain/test_terrain_mesh.cpp)
    target_include_directories(ir_terrain_test PRIVATE terrain)
    target_compile_options(ir_terrain_test PRIVATE -Wall -Wextra)
    add_test(NAME terrain_mesh_core COMMAND ir_terrain_test)
endif()
