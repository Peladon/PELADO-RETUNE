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

# Test-only extension: expose Signalsmith's existing STFT window-warp parameter
# so the probe can measure latency/accuracy trade-offs without changing the VST3.
set(STRETCH_HEADER "${signalsmith-stretch_SOURCE_DIR}/include/signalsmith-stretch/signalsmith-stretch.h")
file(READ "${STRETCH_HEADER}" STRETCH_SOURCE)
set(STRETCH_ANCHOR "void setTransposeFactor(Sample multiplier, Sample tonalityLimit=0) {")
string(FIND "${STRETCH_SOURCE}" "${STRETCH_ANCHOR}" STRETCH_ANCHOR_INDEX)
if(STRETCH_ANCHOR_INDEX EQUAL -1)
    message(FATAL_ERROR "Could not locate Signalsmith Stretch transpose API for test patch.")
endif()
set(STRETCH_ASYMMETRY_METHOD [=[
    // Test-only access to the STFT window warp. Positive values shift the
    // analysis/synthesis window peaks to reduce reported algorithmic latency.
    void setWindowAsymmetry(Sample asymmetry) {
        stft.setInterval(stft.defaultInterval(), stft.kaiser, asymmetry);
        reset();
        tmpPreRollBuffer.resize(outputLatency()*channels);
    }

]=])
string(REPLACE "${STRETCH_ANCHOR}" "${STRETCH_ASYMMETRY_METHOD}${STRETCH_ANCHOR}" STRETCH_SOURCE "${STRETCH_SOURCE}")
file(WRITE "${STRETCH_HEADER}" "${STRETCH_SOURCE}")

add_executable(retune_stretch_probe main.cpp)
target_link_libraries(retune_stretch_probe PRIVATE signalsmith-stretch)
target_include_directories(retune_stretch_probe PRIVATE ${signalsmith-stretch_SOURCE_DIR})

if(MSVC)
    target_compile_options(retune_stretch_probe PRIVATE /O2 /bigobj)
endif()
