cmake_minimum_required(VERSION 3.20)
project(xbox_uwp_platform C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(uwp_split_title STATIC
    src/uwp_split_title.c
)
target_include_directories(uwp_split_title PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_library(uwp_bootstrap STATIC
    src/uwp_bootstrap.c
)
target_include_directories(uwp_bootstrap PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_library(uwp_host_entry STATIC
    src/uwp_host_entry.c
)
target_include_directories(uwp_host_entry PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(uwp_host_entry PUBLIC uwp_bootstrap uwp_split_title)

# Compile-check all libraries under WINAPI_FAMILY_APP (Xbox Dev Mode UWP partition)
add_library(uwp_app_partition_check OBJECT
    src/uwp_split_title.c
    src/uwp_bootstrap.c
    src/uwp_host_entry.c
)
target_include_directories(uwp_app_partition_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_compile_definitions(uwp_app_partition_check PRIVATE
    WINAPI_FAMILY=WINAPI_FAMILY_APP
    _CRT_SECURE_NO_WARNINGS
)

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

add_executable(uwp_bootstrap_test
    tests/uwp_bootstrap_test.c
)
target_link_libraries(uwp_bootstrap_test PRIVATE uwp_bootstrap)

add_executable(uwp_host_entry_test
    tests/uwp_host_entry_test.c
)
target_link_libraries(uwp_host_entry_test PRIVATE uwp_host_entry)
add_dependencies(uwp_host_entry_test dummy_title)

add_test(NAME uwp_split_title_test COMMAND uwp_split_title_test)
add_test(NAME uwp_bootstrap_test COMMAND uwp_bootstrap_test)
add_test(NAME uwp_host_entry_test COMMAND uwp_host_entry_test)
