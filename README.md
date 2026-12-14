# KQPS Windows Application

A lightweight native Windows desktop client for Kabale Quality Primary School (KQPS), written in C with the Win32 API and Microsoft Edge WebView2.

## Current implementation

- Native C/Win32 desktop window.
- Embeds the existing KQPS portal at https://4ebwo9yw.basicdeploy.com/.
- Uses the same online portal, sign-in and school data as the web and Android clients.
- Builds separate x86 (32-bit) and x64 (64-bit) executables.
- Stores the WebView2 user profile under the current Windows user's LocalAppData folder.

## Requirements

Windows 10/11 and the Microsoft Edge WebView2 Runtime. The SDK is downloaded at build time from NuGet and its small static loader is linked into the executable. The full browser runtime is not bundled, keeping the application package smaller. If the runtime is missing, KQPS displays an installation error rather than silently opening an external browser.

## Build

Requirements: Visual Studio 2022 Build Tools (Desktop development with C++ workload) and CMake.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

For 32-bit, use `-A Win32`.

The executable is written to `build/Release/KQPS.exe`.
