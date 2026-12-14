# KQPS Windows Application

A lightweight native Windows desktop client for Kabale Quality Primary School (KQPS), written in C with the Win32 API.

## Goals

- Native Windows executable with a small dependency footprint.
- Connect to the existing KQPS web backend so school data remains shared.
- Keep this project separate from the Android and web source in `pakilino/QUALITY`.
- Build and publish Windows releases automatically with GitHub Actions.

## Build

Requirements: Windows 10/11 and Visual Studio 2022 Build Tools (Desktop development with C++ workload) with CMake.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The executable is written to `build/Release/KQPS.exe`.

## Current status

Initial native application scaffold. Authentication, dashboard data, and school modules will be implemented against the existing KQPS backend after its API contract is inspected. No school data is stored in this Windows client.
