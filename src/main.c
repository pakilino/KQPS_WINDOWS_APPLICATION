#include <windows.h>
#include <objbase.h>
#include <urlmon.h>
#include <wchar.h>
#include "webview_bridge.h"

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.6.0"
#define WEBVIEW2_BOOTSTRAPPER_URL L"https://go.microsoft.com/fwlink/p/?LinkId=2124703"

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HWND g_hwnd;
static wchar_t g_user_data[MAX_PATH];

static BOOL ensure_webview2_runtime(void)
{
    wchar_t temp_dir[MAX_PATH] = { 0 };
    wchar_t installer[MAX_PATH] = { 0 };
    wchar_t command_line[MAX_PATH + 64] = { 0 };
    DWORD temp_length;
    HRESULT download_result;
    STARTUPINFOW startup = { 0 };
    PROCESS_INFORMATION process = { 0 };
    DWORD wait_result;
    BOOL ready;

    if (KQPS_WebView2_IsRuntimeAvailable())
        return TRUE;

    MessageBoxW(NULL,
        L"KQPS needs the Microsoft Edge WebView2 Runtime to display the school portal.\n\n"
        L"It will now download Microsoft's small setup helper and install the shared runtime. "
        L"This is a one-time setup. The browser interface will remain hidden inside KQPS.",
        L"KQPS - One-time setup", MB_OK | MB_ICONINFORMATION);

    temp_length = GetTempPathW(MAX_PATH, temp_dir);
    if (temp_length == 0 || temp_length >= MAX_PATH ||
        GetTempFileNameW(temp_dir, L"KQP", 0, installer) == 0) {
        MessageBoxW(NULL,
            L"KQPS could not prepare the WebView2 installer. Check Windows temporary-folder access and try again.",
            L"KQPS setup error", MB_OK | MB_ICONERROR);
        return FALSE;
    }

    DeleteFileW(installer);
    if (wcscat_s(installer, MAX_PATH, L".exe") != 0) {
        MessageBoxW(NULL, L"KQPS could not prepare the installer filename.",
            L"KQPS setup error", MB_OK | MB_ICONERROR);
        return FALSE;
    }

    download_result = URLDownloadToFileW(
        NULL, WEBVIEW2_BOOTSTRAPPER_URL, installer, 0, NULL);
    if (FAILED(download_result)) {
        DeleteFileW(installer);
        wchar_t message[256];
        swprintf_s(message, 256,
            L"KQPS could not download Microsoft's WebView2 setup helper.\n\n"
            L"Check your internet connection and try again.\n"
            L"Error code: 0x%08lX",
            (unsigned long)download_result);
        MessageBoxW(NULL, message, L"KQPS setup error", MB_OK | MB_ICONERROR);
        return FALSE;
    }

    startup.cb = sizeof(startup);
    swprintf_s(command_line, MAX_PATH + 64, L"\"%ls\" /silent /install", installer);
    if (!CreateProcessW(installer, command_line, NULL, NULL, FALSE,
        CREATE_NO_WINDOW, NULL, NULL, &startup, &process)) {
        DWORD error = GetLastError();
        DeleteFileW(installer);
        wchar_t message[256];
        swprintf_s(message, 256,
            L"KQPS downloaded the setup helper but could not start it.\n"
            L"Windows error: %lu", (unsigned long)error);
        MessageBoxW(NULL, message, L"KQPS setup error", MB_OK | MB_ICONERROR);
        return FALSE;
    }

    wait_result = WaitForSingleObject(process.hProcess, 300000);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    DeleteFileW(installer);

    if (wait_result != WAIT_OBJECT_0) {
        MessageBoxW(NULL,
            L"WebView2 setup has not finished within five minutes. "
            L"Please allow the setup to finish, then reopen KQPS.",
            L"KQPS setup", MB_OK | MB_ICONWARNING);
        return FALSE;
    }

    ready = KQPS_WebView2_IsRuntimeAvailable();
    if (!ready) {
        MessageBoxW(NULL,
            L"The WebView2 Runtime is still unavailable. Check your internet connection "
            L"or Windows installation permissions, then reopen KQPS.",
            L"KQPS setup failed", MB_OK | MB_ICONERROR);
        return FALSE;
    }
    return TRUE;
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

    if (!ensure_webview2_runtime()) {
        CoUninitialize();
        return 1;
    }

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
