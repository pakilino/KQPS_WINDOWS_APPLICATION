cmake_minimum_required(VERSION 3.20)
project(KQPS_WINDOWS_APPLICATION VERSION 0.7.0 LANGUAGES C CXX)

if(NOT WIN32)
    message(FATAL_ERROR "KQPS Windows Application must be built on Windows.")
endif()

set(SCITER_SDK_COMMIT "f33df075d9eb2f8d252cb88f1b2c8096e56197ed")
set(SCITER_INCLUDE_DIR "${CMAKE_BINARY_DIR}/sciter-sdk/include")
file(MAKE_DIRECTORY "${SCITER_INCLUDE_DIR}")

set(SCITER_HEADERS
    sciter-x-api.h sciter-x-types.h sciter-x-def.h sciter-x-dom.h
    sciter-x-request.h sciter-x-msg.h sciter-x-value.h
    sciter-x-behavior.h sciter-x-graphics.h sciter-om.h
    sciter-om-def.h value.h value.hpp aux-slice.h aux-cvt.h
    aux-platform.h
)

foreach(header IN LISTS SCITER_HEADERS)
    set(header_path "${SCITER_INCLUDE_DIR}/${header}")
    if(NOT EXISTS "${header_path}")
        file(DOWNLOAD
            "https://raw.githubusercontent.com/c-smile/sciter-sdk/${SCITER_SDK_COMMIT}/include/${header}"
            "${header_path}" TLS_VERIFY ON STATUS download_status)
        list(GET download_status 0 download_code)
        if(NOT download_code EQUAL 0)
            message(FATAL_ERROR "Could not download Sciter SDK header ${header}: ${download_status}")
        endif()
    endif()
endforeach()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(SCITER_ARCH "x64")
else()
    set(SCITER_ARCH "x32")
endif()

set(SCITER_DLL "${CMAKE_BINARY_DIR}/sciter.dll")
if(NOT EXISTS "${SCITER_DLL}")
    file(DOWNLOAD
        "https://raw.githubusercontent.com/c-smile/sciter-sdk/${SCITER_SDK_COMMIT}/bin.win/${SCITER_ARCH}/sciter.dll"
        "${SCITER_DLL}" TLS_VERIFY ON STATUS sciter_download_status)
    list(GET sciter_download_status 0 sciter_download_code)
    if(NOT sciter_download_code EQUAL 0)
        message(FATAL_ERROR "Could not download Sciter runtime: ${sciter_download_status}")
    endif()
endif()

add_library(kqps_sciter STATIC src/sciter_bridge.cpp)
target_compile_features(kqps_sciter PRIVATE cxx_std_14)
target_compile_definitions(kqps_sciter PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_include_directories(kqps_sciter PRIVATE "${SCITER_INCLUDE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(kqps_sciter PRIVATE user32 gdi32 wininet)

add_executable(KQPS WIN32 src/main.c)
target_compile_features(KQPS PRIVATE c_std_11)
target_compile_definitions(KQPS PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_include_directories(KQPS PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(KQPS PRIVATE kqps_sciter user32)

if(MSVC)
    target_compile_options(KQPS PRIVATE /W4 /O2 /utf-8)
    target_compile_options(kqps_sciter PRIVATE /W4 /O2 /utf-8)
    target_link_options(KQPS PRIVATE /SUBSYSTEM:WINDOWS)
endif()

add_custom_command(TARGET KQPS POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SCITER_DLL}" "$<TARGET_FILE_DIR:KQPS>/sciter.dll"
    COMMENT "Bundling the matching Sciter engine")
