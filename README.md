# KQPS Windows Application

KQPS is a lightweight native Windows desktop shell written primarily in C. It opens the existing Kabale Quality Primary School portal directly inside its own application window.

## User experience

- Opens the KQPS portal automatically at launch.
- No browser tabs, address bar, browser toolbar, browser menus, or external browser window.
- Uses the same online sign-in, portal and school data as the web and Android clients.
- Uses the Microsoft Edge WebView2 Evergreen Runtime; the runtime is not bundled into the KQPS ZIP.
- Builds separate 32-bit (x86) and 64-bit (x64) packages.

## Automatic WebView2 setup

KQPS checks whether the WebView2 Evergreen Runtime is available before opening the portal.

- If the runtime is already installed, KQPS opens normally without an installation step.
- If it is missing, KQPS downloads Microsoft's small Evergreen Bootstrapper from Microsoft's official link and runs it silently.
- The bootstrapper installs the shared Evergreen Runtime for the current user where possible; KQPS does not request administrator elevation.
- KQPS verifies that the runtime is available before opening the portal.
- If setup cannot complete, KQPS displays a specific error instead of opening an external browser.

The bootstrapper is approximately 2 MB. It downloads the actual runtime from Microsoft, so the first-time setup requires an internet connection and can take longer than subsequent launches. The runtime is shared with other WebView2 applications and is not copied into the KQPS package.

Microsoft documentation: https://learn.microsoft.com/microsoft-edge/webview2/concepts/distribution

## Running KQPS

1. Download the package matching Windows architecture: x86 for 32-bit Windows or x64 for 64-bit Windows.
2. Extract the ZIP.
3. Run KQPS.exe.
4. If WebView2 is missing, allow the one-time setup to complete.
5. KQPS then opens the live school portal inside its own window.

## Build from source

Requirements: Visual Studio 2022 Build Tools with the MSVC C/C++ toolchain and CMake. End users do not need these tools.

    cmake -S . -B build -A x64
    cmake --build build --config Release

For 32-bit, use -A Win32. CMake downloads the pinned WebView2 SDK. GitHub Actions creates separate small x86 and x64 ZIP packages; it does not bundle the WebView2 runtime.
