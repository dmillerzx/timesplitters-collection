cmake_minimum_required(VERSION 3.20)

# TimeSplitters 2 (Xbox), statically recompiled on the shared DirectXbox-Recomp
# runtime without writing generated files into external/ submodules.
project(ts2_recomp C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_compile_definitions(
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

set(XBOXRECOMP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../external/DirectXbox-Recomp" CACHE PATH
    "Path to the shared DirectXbox-Recomp runtime")
set(SPLIT2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../external/split2-recomp" CACHE PATH
    "Path to the split2-recomp title repository")
set(TS2_GEN_ROOT "${CMAKE_BINARY_DIR}/recomp_root" CACHE PATH
    "Directory holding generated recomp/gen/*.c and recomp/ts2_region.h")

if(NOT EXISTS "${XBOXRECOMP_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "DirectXbox-Recomp not found at ${XBOXRECOMP_DIR}.")
endif()
if(NOT EXISTS "${SPLIT2_DIR}/src/main.c")
    message(FATAL_ERROR "split2-recomp not found at ${SPLIT2_DIR}.")
endif()

option(RECOMP_ABI_CHECK "Verify callee-saved registers across every call" OFF)
if(RECOMP_ABI_CHECK)
    add_compile_definitions(RECOMP_ABI_CHECK)
endif()

add_subdirectory("${XBOXRECOMP_DIR}" "${CMAKE_BINARY_DIR}/xboxrecomp")
if(COMMAND recomp_title_widescreen)
    recomp_title_widescreen(HOR_PLUS REGISTER 60)
endif()

file(GLOB RECOMP_GEN_SOURCES CONFIGURE_DEPENDS "${TS2_GEN_ROOT}/recomp/gen/*.c")
if(NOT RECOMP_GEN_SOURCES)
    message(FATAL_ERROR "No generated sources in ${TS2_GEN_ROOT}/recomp/gen. Run scripts/build_ts2.py first.")
endif()
if(NOT EXISTS "${TS2_GEN_ROOT}/recomp/ts2_region.h")
    message(FATAL_ERROR "${TS2_GEN_ROOT}/recomp/ts2_region.h is missing. Run scripts/build_ts2.py first.")
endif()

set(TS2_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/ts2_main_wrap.c"
    "${SPLIT2_DIR}/src/recomp_manual.c"
    ${RECOMP_GEN_SOURCES}
)

if(ANDROID)
    add_library(${PROJECT_NAME} OBJECT ${TS2_SOURCES})
    set_target_properties(${PROJECT_NAME} PROPERTIES POSITION_INDEPENDENT_CODE ON)
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/src/ts2_main_wrap.c" PROPERTIES
        COMPILE_DEFINITIONS main=recomp_title_main)
    xboxrecomp_android_libraries(${PROJECT_NAME})
else()
    add_executable(${PROJECT_NAME} ${TS2_SOURCES})
endif()

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE ON)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE xboxrecomp)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${TS2_GEN_ROOT}"
    "${TS2_GEN_ROOT}/recomp"
    "${SPLIT2_DIR}/src"
    "${XBOXRECOMP_DIR}/include"
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        d3d11
        dxgi
        dxguid
        xinput
        winmm
        dbghelp
    )
else()
    set_target_properties(${PROJECT_NAME} PROPERTIES ENABLE_EXPORTS ON)
endif()

if(MSVC)
    target_link_options(${PROJECT_NAME} PRIVATE /LARGEADDRESSAWARE /DEBUG)
    target_compile_options(${PROJECT_NAME} PRIVATE /bigobj /MP)
    string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
endif()

if(COMMAND recomp_add_launcher)
    recomp_add_launcher(${PROJECT_NAME}_launcher ${PROJECT_NAME}.exe)
endif()
