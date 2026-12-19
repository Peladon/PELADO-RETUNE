cmake_minimum_required(VERSION 3.24)
project(RE_TUNE_BACF_Probe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
set(Q_BUILD_PLUG OFF CACHE BOOL "" FORCE)
set(Q_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(Q_BUILD_EXPERIMENTS OFF CACHE BOOL "" FORCE)
set(Q_BUILD_TEST OFF CACHE BOOL "" FORCE)
set(Q_BUILD_IO OFF CACHE BOOL "" FORCE)
set(Q_USE_PFFFT OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    cycfi-q
    GIT_REPOSITORY https://github.com/cycfi/q.git
    GIT_TAG develop
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(cycfi-q)

add_executable(retune_bacf_probe main.cpp)
target_link_libraries(retune_bacf_probe PRIVATE libq)

if(MSVC)
    target_compile_options(retune_bacf_probe PRIVATE /O2 /W4)
endif()
