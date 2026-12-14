# KQPS Windows Application

KQPS is a native Windows desktop client for Kabale Quality Primary School. The application window and lifecycle are written in C with the Win32 API. A small C++ adapter calls Microsoft's supported WebView2 Win32 API to embed the existing portal.

## Current implementation

- Native C/Win32 desktop application.
- Embeds the existing KQPS portal at https://4ebwo9yw.basicdeploy.com/ inside the app window.
- Uses the same online sign-in, portal and school data as the web and Android clients.
- Builds separate x86 (32-bit) and x64 (64-bit) executables.
- Stores the WebView2 profile in the current Windows user's LocalAppData folder.

## Runtime requirement

Windows 10/11 and the Microsoft Edge WebView2 Runtime are required. The build downloads a pinned WebView2 SDK from NuGet and statically links its small loader. The full browser runtime is not bundled, which keeps the application package smaller. If the runtime is missing, KQPS displays an installation message.

## Build

Requirements: Visual Studio 2022 Build Tools (Desktop development with C++ workload) and CMake.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

For 32-bit, use `-A Win32`. The executable is written to `build/Release/KQPS.exe`.
