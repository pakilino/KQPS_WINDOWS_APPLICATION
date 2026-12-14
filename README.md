# KQPS Windows Application — Sciter experiment

This branch is an isolated experiment. The main branch remains the existing WebView2 implementation.

## Purpose

Build a portable KQPS desktop shell using the Sciter embedded HTML/CSS/JavaScript engine. The package includes KQPS.exe and the matching sciter.dll, so no WebView2 runtime installation is needed.

- No address bar, tabs, browser toolbar, or external browser.
- Loads the existing KQPS portal: https://4ebwo9yw.basicdeploy.com/
- Separate x86 (32-bit) and x64 (64-bit) builds.
- CI measures the combined uncompressed files and fails if they exceed 20 MiB.
- The portal itself remains online; bundling the rendering engine does not make the hosted portal available without internet access.

## SDK source and runtime

The build pins the Sciter SDK snapshot at commit f33df075d9eb2f8d252cb88f1b2c8096e56197ed from https://github.com/c-smile/sciter-sdk. The runtime DLL is downloaded during the build and copied beside the executable.

This pinned SDK snapshot is older than the latest Sciter documentation. It is being used as a reproducible compatibility experiment, not represented as the latest Sciter 6 release.

Sciter license: https://github.com/c-smile/sciter-sdk/blob/master/license.htm. The application must include the Sciter attribution/link in an About dialog or equivalent location before public distribution.

## Build

Requirements: Visual Studio 2022 Build Tools with the MSVC C/C++ toolchain and CMake.

    cmake -S . -B build -A x64
    cmake --build build --config Release

For 32-bit Windows use -A Win32. Keep KQPS.exe and sciter.dll together.

## Test status

A successful CI compile and package-size check do not prove that the live portal is compatible. Test sign-in, dashboard pages, forms, reports, navigation, and browser-dependent JavaScript before considering this engine for the main branch.
