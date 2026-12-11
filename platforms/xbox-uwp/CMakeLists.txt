cmake_minimum_required(VERSION 3.20)
project(xbox_uwp_platform C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(uwp_split_title STATIC
    src/uwp_split_title.c
)
target_include_directories(uwp_split_title PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

enable_testing()
add_library(dummy_title SHARED
    tests/dummy_title_dll.c
)
set_target_properties(dummy_title PROPERTIES OUTPUT_NAME "dummy_title")

add_executable(uwp_split_title_test
    tests/uwp_split_title_test.c
)
target_link_libraries(uwp_split_title_test PRIVATE uwp_split_title)
add_dependencies(uwp_split_title_test dummy_title)

add_test(NAME uwp_split_title_test COMMAND uwp_split_title_test)
