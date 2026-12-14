# KQPS Windows Application

KQPS is a lightweight native Windows launcher for Kabale Quality Primary School. The application is written in C using the Windows API.

## Current implementation

- Native C/Win32 executable.
- Opens the existing KQPS portal at https://4ebwo9yw.basicdeploy.com/ in the computer's default web browser.
- Uses the same online sign-in, portal and school data as the web and Android clients.
- Opens the portal automatically when KQPS starts and provides an Open KQPS Portal button to reopen it.
- Builds separate x86 (32-bit) and x64 (64-bit) executables.
- Does not use WebView2, COM browser controls, a bundled browser, or a separately installed runtime.

## Compatibility and requirements

The launcher uses the Windows ShellExecute API to open the HTTPS portal through the browser already registered as the system default. It requires a configured default web browser and an internet connection to use the online portal. It does not install software or change the default browser.

The executable itself is a small native Windows program. The portal's pages and school data remain online, so the web service must be available.

## Build

Requirements for building from source: Visual Studio 2022 Build Tools (Desktop development with C++ workload, including the MSVC C compiler) and CMake. End users do not need these build tools.

    cmake -S . -B build -A x64
    cmake --build build --config Release

For 32-bit, use -A Win32. The executable is written to build/Release/KQPS.exe.
