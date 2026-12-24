cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_C_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

project(Bismuth VERSION 1.1.1)

if (NOT ANDROID)
    if (DEFINED ENV{CMAKE_C_COMPILER})
        set(CMAKE_C_COMPILER $ENV{CMAKE_C_COMPILER})
    endif()
    if (DEFINED ENV{CMAKE_CXX_COMPILER})
        set(CMAKE_CXX_COMPILER $ENV{CMAKE_CXX_COMPILER})
    endif()
endif()

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)

list(FILTER SOURCES EXCLUDE REGEX ".*/unused/.*")

if (ANDROID)
    list(FILTER SOURCES EXCLUDE REGEX ".*/decomp/.*")
endif()

add_library(${PROJECT_NAME} SHARED ${SOURCES})

include(FetchContent)
set(GH_HOST "https://github.com")

FetchContent_Declare(
    glm
    GIT_REPOSITORY "${GH_HOST}/g-truc/glm.git"
    GIT_TAG        0af55ccecd98d4e5a8d1fad7de25ba429d60e863
)

if (NOT ANDROID)
    set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
    set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
    set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
    set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
    set(SKIP_GLSLANG_INSTALL ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        glslang
        GIT_REPOSITORY "${GH_HOST}/KhronosGroup/glslang.git"
        GIT_TAG        vulkan-sdk-1.4.335
    )
    FetchContent_Declare(
        OpenCL-Headers
        GIT_REPOSITORY "${GH_HOST}/KhronosGroup/OpenCL-Headers.git"
        GIT_TAG        v2026.05.29
    )
    FetchContent_MakeAvailable(glm glslang OpenCL-Headers)
    target_link_libraries(${PROJECT_NAME} glm::glm glslang::glslang OpenCL::Headers)
else()
    FetchContent_MakeAvailable(glm)
    target_link_libraries(${PROJECT_NAME} glm::glm GLESv3 EGL)
    target_link_options(${PROJECT_NAME} PRIVATE -Wl,--exclude-libs,ALL)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        BISMUTH_ANDROID=1
        BISMUTH_USE_GLES=1
    )
    target_compile_options(${PROJECT_NAME} PRIVATE -g -O2)
endif()

target_include_directories(${PROJECT_NAME} PRIVATE src)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)
setup_geode_mod(${PROJECT_NAME})
