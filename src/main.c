#include <windows.h>
#include <objbase.h>
#include <wchar.h>
#include "webview_bridge.h"

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.8.0"

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HWND g_hwnd;
static wchar_t g_user_data[MAX_PATH];
static wchar_t g_fixed_runtime[MAX_PATH];

static BOOL locate_fixed_runtime(void)
{
    DWORD length = GetModuleFileNameW(NULL, g_fixed_runtime, MAX_PATH);
    if (!length || length >= MAX_PATH) return FALSE;

    WCHAR *slash = wcsrchr(g_fixed_runtime, L'\\');
    if (!slash) return FALSE;
    *slash = L'\0';

    if (wcscat_s(g_fixed_runtime, MAX_PATH, L"\\FixedRuntime") != 0)
        return FALSE;

    WCHAR browser[MAX_PATH];
    if (swprintf_s(browser, MAX_PATH, L"%ls\\msedgewebview2.exe", g_fixed_runtime) < 0)
        return FALSE;

    DWORD attributes = GetFileAttributesW(browser);
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

static void start_webview(void)
{
    if (!locate_fixed_runtime()) {
        MessageBoxW(g_hwnd,
            L"The KQPS offline browser files are missing or incomplete.\n\n"
            L"Please run the complete KQPS installer again.",
            L"KQPS installation error", MB_OK | MB_ICONERROR);
        PostMessageW(g_hwnd, WM_CLOSE, 0, 0);
        return;
    }

    wchar_t local_app_data[MAX_PATH] = { 0 };
    DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", local_app_data, MAX_PATH);
    if (length > 0 && length < MAX_PATH) {
        wchar_t parent[MAX_PATH];
        if (swprintf_s(parent, MAX_PATH, L"%ls\\KQPS", local_app_data) >= 0) {
            CreateDirectoryW(parent, NULL);
            if (swprintf_s(g_user_data, MAX_PATH, L"%ls\\WebView2", parent) >= 0)
                CreateDirectoryW(g_user_data, NULL);
        }
    }

    HRESULT hr = KQPS_WebView2_Initialize(
        g_hwnd, g_fixed_runtime, g_user_data[0] ? g_user_data : NULL);
    if (FAILED(hr)) {
        wchar_t message[256];
        swprintf_s(message, 256,
            L"KQPS could not start its bundled offline browser.\n\n"
            L"Error code: 0x%08lX",
            (unsigned long)hr);
        MessageBoxW(g_hwnd, message, L"KQPS startup error", MB_OK | MB_ICONERROR);
    }
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE:
        g_hwnd = hwnd;
        start_webview();
        return 0;
    case WM_SIZE:
        KQPS_WebView2_Resize(hwnd);
        return 0;
    case WM_DESTROY:
        KQPS_WebView2_Close();
        CoUninitialize();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command)
{
    (void)previous;
    (void)command_line;
    (void)APP_VERSION;

    HRESULT com_hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(com_hr)) return 1;

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&wc)) {
        CoUninitialize();
        return 1;
    }

    HWND hwnd = CreateWindowExW(0, CLASS_NAME, APP_TITLE,
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1180, 760,
        NULL, NULL, instance, NULL);
    if (!hwnd) {
        CoUninitialize();
        return 1;
    }

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
