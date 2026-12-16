cmake_minimum_required(VERSION 3.14)
project(emc_router VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-O3)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${CMAKE_SOURCE_DIR}/third_party)

add_library(emc_core STATIC
    src/grid.cpp
    src/astar.cpp
    src/net.cpp
    src/router.cpp
    src/emc_model.cpp
    src/parallel_router.cpp
    src/result_json.cpp
    src/config.cpp
)

add_executable(emc_router src/main.cpp)
target_link_libraries(emc_router PRIVATE emc_core)

message(STATUS "Building EMC Router v${PROJECT_VERSION} (C++${CMAKE_CXX_STANDARD})")