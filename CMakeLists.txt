cmake_minimum_required(VERSION 3.20)
project(KQPS_WINDOWS_APPLICATION VERSION 0.6.0 LANGUAGES C CXX RC)

if(NOT WIN32)
    message(FATAL_ERROR "KQPS Windows Application must be built on Windows.")
endif()

set(WEBVIEW2_VERSION "1.0.2903.40")
set(WEBVIEW2_PACKAGE "${CMAKE_BINARY_DIR}/webview2")
set(WEBVIEW2_NUPKG "${CMAKE_BINARY_DIR}/webview2.nupkg")

if(NOT EXISTS "${WEBVIEW2_PACKAGE}/build/native/include/WebView2.h")
    file(DOWNLOAD
        "https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/${WEBVIEW2_VERSION}"
        "${WEBVIEW2_NUPKG}"
        TLS_VERIFY ON
        STATUS WEBVIEW2_DOWNLOAD_STATUS)
    list(GET WEBVIEW2_DOWNLOAD_STATUS 0 WEBVIEW2_DOWNLOAD_CODE)
    if(NOT WEBVIEW2_DOWNLOAD_CODE EQUAL 0)
        message(FATAL_ERROR "Could not download the pinned Microsoft WebView2 SDK: ${WEBVIEW2_DOWNLOAD_STATUS}")
    endif()
    file(MAKE_DIRECTORY "${WEBVIEW2_PACKAGE}")
    file(ARCHIVE_EXTRACT INPUT "${WEBVIEW2_NUPKG}" DESTINATION "${WEBVIEW2_PACKAGE}")
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(WEBVIEW2_ARCH "x64")
else()
    set(WEBVIEW2_ARCH "x86")
endif()

set(WEBVIEW2_INCLUDE "${WEBVIEW2_PACKAGE}/build/native/include")
set(WEBVIEW2_LOADER "${WEBVIEW2_PACKAGE}/build/native/${WEBVIEW2_ARCH}/WebView2LoaderStatic.lib")
if(NOT EXISTS "${WEBVIEW2_INCLUDE}/WebView2.h" OR NOT EXISTS "${WEBVIEW2_LOADER}")
    message(FATAL_ERROR "WebView2 SDK files for ${WEBVIEW2_ARCH} were not found.")
endif()

add_library(kqps_webview STATIC src/webview_bridge.cpp)
target_compile_features(kqps_webview PRIVATE cxx_std_14)
target_compile_definitions(kqps_webview PRIVATE WIN32_LEAN_AND_MEAN)
target_include_directories(kqps_webview PRIVATE "${WEBVIEW2_INCLUDE}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(kqps_webview PRIVATE "${WEBVIEW2_LOADER}" ole32 user32)

add_executable(KQPS WIN32 src/main.c src/kqps.rc)
target_compile_features(KQPS PRIVATE c_std_11)
target_compile_definitions(KQPS PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN)
target_include_directories(KQPS PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(KQPS PRIVATE kqps_webview user32 ole32 urlmon)

if(MSVC)
    target_compile_options(KQPS PRIVATE /W4 /O2 /utf-8)
    target_compile_options(kqps_webview PRIVATE /W4 /O2 /utf-8)
    target_link_options(KQPS PRIVATE /SUBSYSTEM:WINDOWS)
endif()
