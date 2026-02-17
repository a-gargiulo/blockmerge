cmake_minimum_required(VERSION 4.0)

project(blockmerge VERSION 1.0.0)

set(CMAKE_C_COMPILER "/opt/homebrew/opt/llvm@21/bin/clang")
set(CMAKE_CXX_COMPILER "/opt/homebrew/opt/llvm@21/bin/clang++")
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED TRUE)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/build")

file(GLOB SRCS "${CMAKE_SOURCE_DIR}/src/*.c")

add_executable(blockmerge ${SRCS})

target_compile_options(blockmerge PRIVATE
    -g
    -Wall
    -Wextra
    -DBLOCKMERGE_IMPLEMENTATION
)

target_include_directories(blockmerge PRIVATE
    "${CMAKE_SOURCE_DIR}/include"
)
