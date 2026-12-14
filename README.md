# KQPS Windows Application

KQPS is a lightweight native Windows desktop shell written primarily in C. It opens the existing Kabale Quality Primary School portal directly inside its own application window.

## User experience

- Opens the KQPS portal automatically at launch.
- No browser tabs, address bar, browser toolbar, browser menus, or external browser window.
- Uses the same online sign-in, portal and school data as the web and Android clients.
- Uses the Microsoft Edge WebView2 Evergreen Runtime already installed on the computer; the runtime is not bundled.
- Builds separate 32-bit (x86) and 64-bit (x64) packages.

## Runtime requirement

A website needs a web-rendering engine. KQPS uses Microsoft Edge WebView2 internally but does not show a browser interface. To keep the download very small, the WebView2 runtime is not included in the ZIP.

If WebView2 is not installed, KQPS displays a message explaining that the Microsoft Edge WebView2 Runtime is required. Install the Evergreen Runtime for the matching Windows architecture, then reopen KQPS. KQPS does not fall back to opening the portal in your normal browser.

Microsoft download page: https://developer.microsoft.com/microsoft-edge/webview2/

## Running KQPS

1. Download the package matching Windows architecture: x86 for 32-bit Windows or x64 for 64-bit Windows.
2. Extract the ZIP.
3. Run KQPS.exe.
4. Ensure an internet connection is available to access the live school portal.

The package contains the KQPS executable only. No setup wizard is included.

## Build from source

Requirements: Visual Studio 2022 Build Tools with the MSVC C/C++ toolchain and CMake. End users do not need these tools.

    cmake -S . -B build -A x64
    cmake --build build --config Release

For 32-bit, use -A Win32. CMake downloads the pinned WebView2 SDK. GitHub Actions creates separate small x86 and x64 ZIP packages; it does not download or bundle the WebView2 runtime.
