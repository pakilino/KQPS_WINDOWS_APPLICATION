#include <windows.h>
#include <objbase.h>
#include <wchar.h>
#include "webview_bridge.h"

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.4.0"

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HWND g_hwnd;
static wchar_t g_user_data[MAX_PATH];
static wchar_t g_runtime_path[MAX_PATH];

static BOOL build_runtime_path(void)
{
    wchar_t exe_path[MAX_PATH];
    DWORD length = GetModuleFileNameW(NULL, exe_path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return FALSE;
    wchar_t *last_slash = wcsrchr(exe_path, L'\\');
    if (!last_slash) return FALSE;
    *last_slash = L'\0';
    if (swprintf_s(g_runtime_path, MAX_PATH, L"%ls\\FixedRuntime", exe_path) < 0) return FALSE;
    wchar_t runtime_exe[MAX_PATH];
    if (swprintf_s(runtime_exe, MAX_PATH, L"%ls\\msedgewebview2.exe", g_runtime_path) < 0) return FALSE;
    DWORD attributes = GetFileAttributesW(runtime_exe);
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

static void prepare_runtime_permissions(void)
{
    wchar_t system_dir[MAX_PATH];
    wchar_t icacls[MAX_PATH];
    wchar_t command[MAX_PATH * 3];
    if (!GetSystemDirectoryW(system_dir, MAX_PATH)) return;
    if (swprintf_s(icacls, MAX_PATH, L"%ls\\icacls.exe", system_dir) < 0) return;
    if (swprintf_s(command, MAX_PATH * 3,
        L"\"%ls\" \"%ls\" /grant *S-1-15-2-2:(OI)(CI)(RX) *S-1-15-2-1:(OI)(CI)(RX)",
        icacls, g_runtime_path) < 0) return;

    STARTUPINFOW startup = { 0 };
    PROCESS_INFORMATION process = { 0 };
    startup.cb = sizeof(startup);
    if (CreateProcessW(icacls, command, NULL, NULL, FALSE, CREATE_NO_WINDOW,
        NULL, NULL, &startup, &process)) {
        WaitForSingleObject(process.hProcess, INFINITE);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
}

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

    if (!build_runtime_path()) {
        MessageBoxW(g_hwnd,
            L"The KQPS browser components are missing. Extract the complete KQPS package and try again.",
            L"KQPS", MB_OK | MB_ICONERROR);
        return;
    }

    prepare_runtime_permissions();

    HRESULT hr = KQPS_WebView2_Initialize(
        g_hwnd, g_runtime_path, g_user_data[0] ? g_user_data : NULL);
    if (FAILED(hr)) {
        MessageBoxW(g_hwnd,
            L"KQPS could not initialise its embedded browser. Please try again.",
            L"KQPS", MB_OK | MB_ICONERROR);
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
