cmake_minimum_required(VERSION 3.10)
project(miniscript CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(SOURCES
    src/main.cpp
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    src/compiler/bytecode.cpp
    src/compiler/compiler.cpp
    src/vm/vm.cpp
)

add_executable(miniscript ${SOURCES})
target_include_directories(miniscript PRIVATE src)
