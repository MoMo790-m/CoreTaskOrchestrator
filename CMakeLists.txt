cmake_minimum_required(VERSION 3.15)
project(RADTO CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(radto
    src/main.cpp
)

target_include_directories(radto PRIVATE include)
