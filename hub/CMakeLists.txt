cmake_minimum_required(VERSION 3.20)
project(ts_collection_hub C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(hub_config STATIC
    src/collection_config.c
)
target_include_directories(hub_config PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_executable(ts_collection_hub
    src/main.c
)
target_link_libraries(ts_collection_hub PRIVATE hub_config)

enable_testing()
add_executable(hub_config_test
    tests/hub_config_test.c
)
target_link_libraries(hub_config_test PRIVATE hub_config)
add_test(NAME hub_config_test COMMAND hub_config_test)
