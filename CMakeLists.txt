cmake_minimum_required(VERSION 3.24)
project(IncreasedStashBagSizeVISE VERSION 1.1.0 LANGUAGES CXX)

# Either an installed VISE SDK (-DCMAKE_PREFIX_PATH=<VISE-Offline-Luau-*-windows-x64>)
# or the headers from a VISE checkout (-DVISE_SDK_INCLUDE_DIR=<VISE>/sdk/include).
set(VISE_SDK_INCLUDE_DIR "" CACHE PATH "Path to VISE sdk/include (if not using find_package)")

if(NOT TARGET vise::sdk_cpp)
    find_package(VISE 0.1 CONFIG QUIET)
endif()

if(NOT TARGET vise::sdk_cpp)
    if(NOT EXISTS "${VISE_SDK_INCLUDE_DIR}/vise.hpp")
        message(FATAL_ERROR
            "VISE SDK not found. Pass -DCMAKE_PREFIX_PATH=<VISE SDK kit> "
            "or -DVISE_SDK_INCLUDE_DIR=<path/to/VISE/sdk/include>.")
    endif()
    add_library(isb_vise_sdk INTERFACE)
    target_include_directories(isb_vise_sdk INTERFACE "${VISE_SDK_INCLUDE_DIR}")
    target_compile_features(isb_vise_sdk INTERFACE cxx_std_20)
    add_library(vise::sdk_cpp ALIAS isb_vise_sdk)
endif()

add_library(IncreasedStashBagSize MODULE src/plugin.cpp)
target_link_libraries(IncreasedStashBagSize PRIVATE vise::sdk_cpp)
target_compile_features(IncreasedStashBagSize PRIVATE cxx_std_20)

set_target_properties(IncreasedStashBagSize PROPERTIES
    CXX_EXTENSIONS OFF
    PREFIX ""
    SUFFIX ".asi"
    # Static CRT: no VC++ redistributable needed on the player's machine.
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
)

if(MSVC)
    # /EHa is not needed: __try/__except is structured exception handling.
    target_compile_options(IncreasedStashBagSize PRIVATE /W4 /permissive- /utf-8)
endif()
