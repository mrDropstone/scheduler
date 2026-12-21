cmake_minimum_required(VERSION 3.21)
project(scheduler LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_SOURCE_DIR}/external/or-tools")

add_library(pfd INTERFACE)
add_library(nlohmann_json INTERFACE)
target_include_directories(nlohmann_json SYSTEM INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/external/json/include"
    pfd SYSTEM INTERFACE 
    "${CMAKE_CURRENT_SOURCE_DIR}/external/pfd"
)

include(FetchContent)

FetchContent_Declare(
    Slint
    GIT_REPOSITORY https://github.com/slint-ui/slint.git
    GIT_TAG release/1
    SOURCE_SUBDIR api/cpp
)
FetchContent_MakeAvailable(Slint)


find_package(ortools CONFIG REQUIRED)

add_executable(scheduler src/main.cpp src/csv.cpp src/scheduler.cpp src/utils.cpp src/app.cpp)

slint_target_sources(scheduler ui/main.slint)

target_link_libraries(scheduler
    PRIVATE ortools::ortools
    PRIVATE nlohmann_json
    PRIVATE Slint::Slint
    PRIVATE pfd
)
