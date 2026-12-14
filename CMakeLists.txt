cmake_minimum_required(VERSION 3.20)
project(KQPS_WINDOWS_APPLICATION VERSION 0.2.0 LANGUAGES C)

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

add_executable(KQPS WIN32 src/main.c)
target_compile_features(KQPS PRIVATE c_std_11)
target_compile_definitions(KQPS PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN COBJMACROS CINTERFACE)
target_include_directories(KQPS PRIVATE "${WEBVIEW2_INCLUDE}")
target_link_libraries(KQPS PRIVATE "${WEBVIEW2_LOADER}" user32 gdi32 ole32 shell32)
if(MSVC)
    target_compile_options(KQPS PRIVATE /W4 /O2 /utf-8)
    target_link_options(KQPS PRIVATE /SUBSYSTEM:WINDOWS)
endif()
