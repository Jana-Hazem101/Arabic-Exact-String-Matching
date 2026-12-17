cmake_minimum_required(VERSION 3.20)
project(ArabicStringMatching LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(algorithms_project main.cpp)
target_compile_definitions(algorithms_project PRIVATE PROJECT_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

if(MSVC)
    target_compile_options(algorithms_project PRIVATE $<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>:/O2> /W4 /utf-8)
else()
    target_compile_options(algorithms_project PRIVATE $<$<OR:$<CONFIG:Release>,$<CONFIG:RelWithDebInfo>>:-O2> -Wall -Wextra -pedantic)
endif()
