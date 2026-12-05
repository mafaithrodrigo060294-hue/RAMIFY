cmake_minimum_required(VERSION 3.16)
project(RAMIFY C)

# RAMIFY uses C11 and raylib 6.2. Point CMAKE_PREFIX_PATH at your raylib
# installation if CMake cannot find the raylib package automatically.
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(raylib REQUIRED)

add_executable(RAMIFY
    main.c
    src/game.c
    src/maze_generation.c
    src/spawn_point.c
    src/fog_of_war.c
    src/player_movement.c
    src/level.c
    src/ui.c
    src/enemy_ai.c
    src/save_system.c
    src/audio.c
    src/rendering.c
)

target_include_directories(RAMIFY PRIVATE include)
target_link_libraries(RAMIFY PRIVATE raylib)

if (WIN32)
    target_link_libraries(RAMIFY PRIVATE winmm gdi32 opengl32)
endif()

if (MSVC)
    target_compile_options(RAMIFY PRIVATE /W4)
else()
    target_compile_options(RAMIFY PRIVATE -Wall -Wextra -Wpedantic)
    # MinGW and Unix toolchains use libm for the math helpers in rendering.c.
    target_link_libraries(RAMIFY PRIVATE m)
endif()

# Run from the project root so assets/ and saves/ relative paths resolve.
set_target_properties(RAMIFY PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

include(CTest)
if (BUILD_TESTING)
    add_executable(ramify_algorithm_tests
        tests/maze_algorithm_tests.c
        src/maze_generation.c
        src/spawn_point.c
    )
    target_include_directories(ramify_algorithm_tests PRIVATE include)
    target_link_libraries(ramify_algorithm_tests PRIVATE raylib)
    add_test(NAME ramify_algorithm_tests COMMAND ramify_algorithm_tests)
endif()
