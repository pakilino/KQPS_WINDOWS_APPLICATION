# KQPS Windows Application

KQPS is a native Windows desktop shell written primarily in C. It opens the existing Kabale Quality Primary School portal directly inside its own application window.

## User experience

- Opens the KQPS portal automatically at launch.
- No browser tabs, address bar, browser toolbar, or external browser window.
- Uses the same online sign-in, portal and school data as the web and Android clients.
- The WebView2 rendering engine is bundled in the portable package; users do not need to install WebView2 or another browser.
- Builds separate 32-bit (x86) and 64-bit (x64) packages.

## Packaging note

A website needs a web-rendering engine. KQPS therefore uses Microsoft Edge WebView2 internally, but does not present a browser interface. The portable ZIP includes the matching Microsoft Fixed Version runtime. This avoids the missing-runtime error on computers without the Evergreen WebView2 Runtime.

The runtime adds several hundred megabytes to the package. Microsoft requires Fixed Version binaries to ship with the application and be updated by the publisher. The build workflow downloads the runtime from Microsoft's official catalog.

## Running KQPS

1. Download the package matching Windows architecture: x86 for 32-bit Windows or x64 for 64-bit Windows.
2. Extract the entire ZIP to a normal local folder.
3. Run KQPS.exe from that folder. Do not move the EXE away from the FixedRuntime folder.

No setup wizard or separate browser installation is required. An internet connection is required to access the live school portal.

## Build from source

Requirements: Visual Studio 2022 Build Tools with the MSVC C/C++ toolchain and CMake. End users do not need these tools.

    cmake -S . -B build -A x64
    cmake --build build --config Release

For 32-bit, use -A Win32. CMake downloads the pinned WebView2 SDK. GitHub Actions also downloads and packages the matching Microsoft Fixed Version runtime.
