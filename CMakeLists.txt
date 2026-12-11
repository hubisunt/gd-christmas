cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(GDChristmas VERSION 1.0.0)

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# stb (lectura/escritura de imagenes), descargado en la compilacion
CPMAddPackage(
    NAME stb
    GITHUB_REPOSITORY nothings/stb
    GIT_TAG 6b5799bae8a1fe3792691ef4b72ae26434c3e799
    DOWNLOAD_ONLY YES
)

target_include_directories(${PROJECT_NAME} PRIVATE include ${stb_SOURCE_DIR})
target_compile_definitions(${PROJECT_NAME} PRIVATE MORE_ICONS_EVENTS)

setup_geode_mod(${PROJECT_NAME})
