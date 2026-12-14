# KQPS Windows — WebView2 Fixed Version

KQPS is a native Windows desktop wrapper for the live school portal.

## Complete offline installation

This branch builds separate x86 and x64 standalone setup executables. Each setup contains KQPS.exe, the Microsoft Edge WebView2 Fixed Version Runtime 159.0.4402.55 for the matching architecture, and all required runtime files.

The installer does not download or install a browser runtime. It copies the bundled runtime into the KQPS application directory and configures the Windows AppContainer read/execute permissions required by modern Fixed Version runtimes.

The installer itself can be transferred and run without internet access. Using the KQPS portal still requires internet, because the school website is hosted online.

## Package sizes

Microsoft documents that Fixed Version runtime binaries are over 250 MB. The complete setup will therefore be hundreds of megabytes, not under the former 20 MB target. The x86 and x64 installers contain different runtime builds.

## Runtime maintenance

Fixed Version does not update itself. KQPS releases must periodically update the bundled runtime to include current security fixes. The runtime version and CAB SHA-256 values are pinned in the GitHub Actions workflow.

## Build

GitHub Actions builds KQPS for x86 and x64, downloads the pinned Fixed Version CAB, verifies its SHA-256, extracts the runtime, checks for msedgewebview2.exe, and builds a standalone Inno Setup installer containing both the app and runtime.

The app passes the local FixedRuntime folder as WebView2's browserExecutableFolder parameter.

Fixed Version binaries are bundled with KQPS; they are not installed as a machine-wide WebView2 Runtime. The Fixed Runtime folder must remain alongside KQPS.exe under the installation directory.
