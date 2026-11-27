cmake_minimum_required(VERSION 3.22)
if(APPLE)
    project(dsp VERSION 0.1.0 LANGUAGES C CXX OBJCXX)
else()
    project(dsp VERSION 0.1.0 LANGUAGES C CXX)
endif()

# Ableton Live 10 on Apple Silicon runs as x86_64 (Rosetta); arm64-only
# plugins are invisible to it. Universal binaries work in Live 10 and native Live 11+.
if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build architectures" FORCE)
endif()

add_subdirectory(JUCE)

add_library(dsp INTERFACE)
target_include_directories(dsp INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(dsp INTERFACE cxx_std_17)

add_subdirectory(plugin)
