cmake_minimum_required(VERSION 3.16)
project(mandelbrot_openmp C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(OpenMP REQUIRED)

add_library(mandelbrot_core src/mandelbrot.c)
target_include_directories(mandelbrot_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(mandelbrot_core PUBLIC OpenMP::OpenMP_C)

add_executable(mandelbrot_cli src/cli_main.c)
target_link_libraries(mandelbrot_cli PRIVATE mandelbrot_core)

message(STATUS "Build target: mandelbrot_cli")
