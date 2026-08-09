cmake_minimum_required(VERSION 3.21)

project(
    spatial
    VERSION 0.1.0
    DESCRIPTION "Spatial query engine for remote sensing change detection"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(GDAL REQUIRED)

add_library(spatial SHARED)
target_sources(spatial PRIVATE src/tiff_io.cpp src/stats.cpp)
target_include_directories(spatial PRIVATE include)
target_link_libraries(spatial PRIVATE GDAL::GDAL)


add_executable(test_main tests/main.cpp)
target_include_directories(test_main PRIVATE include)
target_link_libraries(test_main PRIVATE spatial)

find_package(Python COMPONENTS Interpreter Development REQUIRED)
find_package(nanobind REQUIRED)

nanobind_add_module(_spatial src/bindings.cpp)
target_include_directories(_spatial PRIVATE include)
target_link_libraries(_spatial PRIVATE spatial)