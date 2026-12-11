cmake_minimum_required(VERSION 3.20)
project(ts_collection_hub C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(_sdl_prebuilt "${CMAKE_CURRENT_SOURCE_DIR}/../build/pc-runtime/third_party/SDL")
if(EXISTS "${_sdl_prebuilt}/SDL3Config.cmake")
    find_package(SDL3 CONFIG REQUIRED PATHS "${_sdl_prebuilt}" NO_DEFAULT_PATH)
else()
    find_package(SDL3 CONFIG REQUIRED)
endif()

add_library(hub_config STATIC
    src/collection_config.c
)
target_include_directories(hub_config PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

add_executable(ts_collection_hub
    src/main.c
    src/hub_ui.c
)
target_link_libraries(ts_collection_hub PRIVATE hub_config SDL3::SDL3)

if(WIN32)
    set_target_properties(ts_collection_hub PROPERTIES WIN32_EXECUTABLE ON)
    if(MSVC)
        target_link_options(ts_collection_hub PRIVATE /ENTRY:mainCRTStartup)
    endif()
endif()

enable_testing()
add_executable(hub_config_test
    tests/hub_config_test.c
)
target_link_libraries(hub_config_test PRIVATE hub_config)
add_test(NAME hub_config_test COMMAND hub_config_test)
