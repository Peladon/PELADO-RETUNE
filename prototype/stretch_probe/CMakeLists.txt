cmake_minimum_required(VERSION 3.24)
project(RE_TUNE_StretchProbe LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    signalsmith-stretch
    GIT_REPOSITORY https://github.com/Signalsmith-Audio/signalsmith-stretch.git
    GIT_TAG main
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(signalsmith-stretch)

add_executable(retune_stretch_probe main.cpp)
target_link_libraries(retune_stretch_probe PRIVATE signalsmith-stretch)
target_include_directories(retune_stretch_probe PRIVATE ${signalsmith-stretch_SOURCE_DIR})

if(MSVC)
    target_compile_options(retune_stretch_probe PRIVATE /O2 /bigobj)
endif()
