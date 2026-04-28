find_package(SDL2 REQUIRED)
pkg_check_modules(MGBA mgba)
if(NOT MGBA_FOUND)
    find_library(MGBA_LIBRARIES NAMES mgba
        PATHS /usr/lib /usr/local/lib)
    find_path(MGBA_INCLUDE_DIRS mgba/core/core.h
        PATHS /usr/include /usr/local/include)
endif()

add_executable(test_input test_input.c ../src/input.c)
target_include_directories(test_input PRIVATE
    ${SDL2_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_input PRIVATE ${SDL2_LIBRARIES})

add_executable(test_sync test_sync.c ../src/sync.c)
target_include_directories(test_sync PRIVATE
    ${SDL2_INCLUDE_DIRS} ${MGBA_INCLUDE_DIRS} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(test_sync PRIVATE
    ${SDL2_LIBRARIES} ${MGBA_LIBRARIES})

add_test(NAME test_input COMMAND test_input)
add_test(NAME test_sync  COMMAND test_sync)
