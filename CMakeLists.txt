cmake_minimum_required(VERSION 3.16)
project(dag-scheduler CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# default: Debug
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type: Debug | Release | RelWithDebInfo" FORCE)
endif()

add_library(compiler_warnings INTERFACE)
target_compile_options(compiler_warnings INTERFACE -Wall -Wextra -Wpedantic -Werror)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(nlohmann_json REQUIRED)

add_executable(dag-scheduler
    src/main.cpp
    src/config.cpp
    src/graph.cpp
    src/process_manager.cpp
    src/scheduler.cpp
)

target_include_directories(dag-scheduler PRIVATE include)
target_link_libraries(dag-scheduler PRIVATE compiler_warnings nlohmann_json::nlohmann_json)
