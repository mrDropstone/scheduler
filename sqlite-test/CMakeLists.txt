cmake_minimum_required(VERSION 3.14)

project(test LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SQLite3 REQUIRED)


add_executable(test main.cpp)

target_link_libraries(test PRIVATE SQLite::SQLite3)
