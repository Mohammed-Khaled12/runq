cmake_minimum_required(VERSION 3.16)
project(runq LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_GUI "Build Qt6 GUI" OFF)

add_library(runq_core
        src/Engine.cpp
        src/core/Scheduler.cpp
        src/core/Formatter.cpp
        src/bonus/Memory.cpp
)
target_include_directories(runq_core PUBLIC src)
if (MSVC)
    target_compile_options(runq_core PRIVATE /W4)
else ()
    target_compile_options(runq_core PRIVATE -Wall -Wextra)
endif ()

add_executable(runq_cli cli/main.cpp)
target_link_libraries(runq_cli PRIVATE runq_core)

if (BUILD_GUI)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    set(CMAKE_AUTOMOC ON)
    add_executable(runq_gui gui/main.cpp)
    target_link_libraries(runq_gui PRIVATE runq_core Qt6::Widgets)
endif ()