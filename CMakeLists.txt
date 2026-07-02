cmake_minimum_required(VERSION 3.10)
project(8-but-church-organ LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

find_package(PkgConfig REQUIRED)

# PortAudio
pkg_check_modules(PORTAUDIO REQUIRED IMPORTED_TARGET portaudio-2.0)

# RtMidi
pkg_check_modules(RTMIDI REQUIRED IMPORTED_TARGET rtmidi)

# Create executable
add_executable(8-bit-church-organ main.cpp)

# Link libraries
target_link_libraries(8-bit-church-organ PRIVATE 
    PkgConfig::PORTAUDIO 
    PkgConfig::RTMIDI
)

# IMPORTANT: Add include directories
target_include_directories(8-bit-church-organ PRIVATE 
    ${PORTAUDIO_INCLUDE_DIRS}
    ${RTMIDI_INCLUDE_DIRS}
)

# Debug info
message(STATUS "PortAudio includes: ${PORTAUDIO_INCLUDE_DIRS}")
message(STATUS "RtMidi includes: ${RTMIDI_INCLUDE_DIRS}")