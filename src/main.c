#include <windows.h>
#include <objbase.h>
#include <wchar.h>
#include "webview_bridge.h"

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.5.0"

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HWND g_hwnd;
static wchar_t g_user_data[MAX_PATH];

static void start_webview(void)
{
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
        g_hwnd, NULL, g_user_data[0] ? g_user_data : NULL);
    if (FAILED(hr)) {
        wchar_t message[256];
        swprintf_s(message, 256,
            L"KQPS could not start its embedded web view.\n\n"
            L"WebView2 initialization failed immediately.\n"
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
