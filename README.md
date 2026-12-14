# KQPS Windows — Lightweight System WebView2

KQPS is a small native Windows desktop wrapper for the live school portal.

## Lightweight offline installation

The x86 and x64 setup programs contain the KQPS application only. They do not bundle the Chromium browser engine, download a browser during installation, or require an internet connection to install the KQPS files.

KQPS uses the Microsoft Edge WebView2 Runtime already installed on Windows through the WebView2 system runtime loader. It does not use a browser window, address bar, tabs, or browser controls.

## WebView2 Runtime requirement

The Microsoft Edge WebView2 Runtime must already be installed on the computer. It is commonly installed alongside Microsoft Edge and other Windows applications, but it is not guaranteed to be present on every Windows installation.

If it is missing, KQPS displays a clear startup message. Install the Microsoft Edge WebView2 Runtime separately, then reopen KQPS. The KQPS setup itself remains fully offline and does not download the runtime.

## Internet requirement

Installing KQPS is offline. Opening the school portal still requires an internet connection because the KQPS website is hosted online.

## Build

GitHub Actions builds separate x86 and x64 native applications and lightweight Inno Setup installers. The WebView2 SDK is used only at build time; it is not copied into the installer as a browser runtime.

KQPS calls CreateCoreWebView2EnvironmentWithOptions with a null browserExecutableFolder so WebView2 locates the installed system runtime.
