cmake_minimum_required(VERSION 3.16)
project(pokemon-coop C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
find_package(SDL2 REQUIRED)

pkg_check_modules(MGBA mgba)
if(NOT MGBA_FOUND)
    find_library(MGBA_LIBRARIES NAMES mgba
        PATHS /usr/lib /usr/local/lib)
    find_path(MGBA_INCLUDE_DIRS mgba/core/core.h
        PATHS /usr/include /usr/local/include)
    if(NOT MGBA_LIBRARIES OR NOT MGBA_INCLUDE_DIRS)
        message(FATAL_ERROR
            "libmgba not found. Install libmgba-dev or build mGBA from source.")
    endif()
endif()

add_executable(pokemon-coop
    src/main.c
    src/emulator.c
    src/renderer.c
    src/input.c
    src/audio.c
    src/sync.c
)

target_include_directories(pokemon-coop PRIVATE
    ${SDL2_INCLUDE_DIRS}
    ${MGBA_INCLUDE_DIRS}
    src
)

target_link_libraries(pokemon-coop PRIVATE
    ${SDL2_LIBRARIES}
    ${MGBA_LIBRARIES}
    m
)

enable_testing()
add_subdirectory(tests)
