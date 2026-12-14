cmake_minimum_required(VERSION 3.20)
project(KQPS_WINDOWS_APPLICATION VERSION 0.1.0 LANGUAGES C)

if(NOT WIN32)
    message(FATAL_ERROR "KQPS Windows Application must be built on Windows.")
endif()

add_executable(KQPS WIN32
    src/main.c
)

target_compile_features(KQPS PRIVATE c_std_11)
target_compile_definitions(KQPS PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(KQPS PRIVATE user32 gdi32)

if(MSVC)
    target_compile_options(KQPS PRIVATE /W4 /O2 /utf-8)
    target_link_options(KQPS PRIVATE /SUBSYSTEM:WINDOWS)
endif()
