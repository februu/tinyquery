cmake_minimum_required(VERSION 4.4)
project(tq LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(tq
    src/main.cpp
    src/query/query.cpp
    src/query/lexer.cpp
    src/query/parser.cpp
    src/csv/csv.cpp
)

target_include_directories(tq PRIVATE src)

if(MSVC)
    target_compile_options(tq PRIVATE /W4)
else()
    target_compile_options(tq PRIVATE -Wall -Wextra -Wpedantic)
endif()