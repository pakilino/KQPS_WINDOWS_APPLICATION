#include <windows.h>
#include <wchar.h>
#include "sciter_bridge.h"
#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.7.0"
static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE: {
        WCHAR error[512] = L"";
        if (!KQPS_Sciter_Initialize(hwnd, error, (DWORD)(sizeof(error) / sizeof(error[0])), TRUE)) {
            WCHAR message_text[768] = L"KQPS could not start its embedded Sciter engine.\n\n";
            if (error[0]) {
                wcscat_s(message_text, 768, error);
            } else {
                wcscat_s(message_text, 768, L"An unknown startup error occurred.");
            }
            MessageBoxW(hwnd, message_text, L"KQPS startup error", MB_OK | MB_ICONERROR);
            PostQuitMessage(1);
            return -1;
        }
        return 0;
    }
    case WM_SIZE: KQPS_Sciter_Resize(hwnd); return 0;
    case WM_DESTROY: KQPS_Sciter_Close(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command)
{
    (void)previous; (void)APP_VERSION;
    if (command_line && _wcsicmp(command_line, L"--self-test") == 0) {
        WCHAR error[512] = L"";
        BOOL passed = KQPS_Sciter_SmokeTest(error, (DWORD)(sizeof(error) / sizeof(error[0])));
        HANDLE log = CreateFileW(L"sciter-smoke-test.log", GENERIC_WRITE, FILE_SHARE_READ,
            NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (log != INVALID_HANDLE_VALUE) {
            const WCHAR *result = passed ? L"PASS: Sciter DLL, API, child window and local HTML load succeeded.\r\n"
                : (error[0] ? error : L"FAIL: Unknown Sciter runtime smoke-test failure.");
            DWORD bytes = (DWORD)(wcslen(result) * sizeof(WCHAR));
            DWORD written = 0;
            WriteFile(log, result, bytes, &written, NULL);
            CloseHandle(log);
        }
        return passed ? 0 : 2;
    }

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc); wc.lpfnWndProc = window_proc; wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW); wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); wc.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&wc)) return 1;
    HWND hwnd = CreateWindowExW(0, CLASS_NAME, APP_TITLE, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1180, 760, NULL, NULL, instance, NULL);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show_command); UpdateWindow(hwnd);
    MSG msg; int result;
    while ((result = (int)GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    return result == -1 ? 1 : (int)msg.wParam;
}
