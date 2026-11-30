# Минимальная версия CMake
cmake_minimum_required(VERSION 3.10)

# Название проекта и версия C++
project(emc_router VERSION 1.0 LANGUAGES CXX)

# Стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Добавляем папку include для поиска заголовочных файлов
include_directories(${CMAKE_SOURCE_DIR}/include)

# Оптимизация для релизной сборки
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-O3)
endif()

# Исполняемый файл
add_executable(emc_router
    src/main.cpp
    src/grid.cpp
    src/astar.cpp
    src/io.cpp
)

# Вывод информации при сборке
message(STATUS "Building EMC Router v${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
