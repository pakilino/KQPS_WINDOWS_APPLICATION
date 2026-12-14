#include <windows.h>
#include <shellapi.h>

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.3.0"
#define PORTAL_URL L"https://4ebwo9yw.basicdeploy.com/"
#define ID_OPEN_PORTAL 1001

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";

static void open_portal(HWND owner)
{
    HINSTANCE result = ShellExecuteW(
        owner, L"open", PORTAL_URL, NULL, NULL, SW_SHOWNORMAL);

    if ((INT_PTR)result <= 32) {
        MessageBoxW(owner,
            L"KQPS could not open the school portal. Check your internet connection and make sure a default web browser is configured.",
            L"KQPS", MB_OK | MB_ICONERROR);
    }
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE:
        CreateWindowExW(0, L"STATIC",
            L"Kabale Quality Primary School",
            WS_CHILD | WS_VISIBLE,
            28, 28, 440, 32, hwnd, NULL,
            (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE), NULL);

        CreateWindowExW(0, L"STATIC",
            L"The KQPS portal opens in your computer's default web browser.\n"
            L"No additional browser runtime or software installation is required.",
            WS_CHILD | WS_VISIBLE,
            28, 72, 460, 54, hwnd, NULL,
            (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE), NULL);

        CreateWindowExW(0, L"BUTTON", L"Open KQPS Portal",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
            28, 145, 180, 38, hwnd, (HMENU)(INT_PTR)ID_OPEN_PORTAL,
            (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE), NULL);

        CreateWindowExW(0, L"STATIC",
            L"Version: " APP_VERSION L" | Developed by EDITEK SOLUTIONS",
            WS_CHILD | WS_VISIBLE,
            28, 205, 460, 22, hwnd, NULL,
            (HINSTANCE)GetWindowLongPtrW(hwnd, GWLP_HINSTANCE), NULL);

        open_portal(hwnd);
        return 0;

    case WM_COMMAND:
        if (LOWORD(wparam) == ID_OPEN_PORTAL) {
            open_portal(hwnd);
            return 0;
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command)
{
    WNDCLASSEXW wc = { 0 };
    HWND hwnd;
    MSG msg;

    (void)previous;
    (void)command_line;

    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;

    if (!RegisterClassExW(&wc)) return 1;

    hwnd = CreateWindowExW(
        0, CLASS_NAME, APP_TITLE,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 540, 300,
        NULL, NULL, instance, NULL);

    if (!hwnd) return 1;

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
