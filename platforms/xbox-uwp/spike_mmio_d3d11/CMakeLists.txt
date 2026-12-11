cmake_minimum_required(VERSION 3.20)
project(spike_mmio_d3d11 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(spike_mmio_d3d11 WIN32
    src/main.cpp
)

target_compile_definitions(spike_mmio_d3d11 PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
    WINAPI_FAMILY=WINAPI_FAMILY_APP
)

target_compile_options(spike_mmio_d3d11 PRIVATE /EHsc /await)

target_link_libraries(spike_mmio_d3d11 PRIVATE
    windowsapp.lib
    d3d11.lib
    dxgi.lib
)
