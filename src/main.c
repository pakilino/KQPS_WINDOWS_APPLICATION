#include <windows.h>
#include <objbase.h>
#include <wchar.h>
#include <wctype.h>
#include <math.h>
#include "webview_bridge.h"

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.8.1"
#define IDI_KQPS 101
#define LOADING_TIMER 742

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HWND g_hwnd;
static wchar_t g_user_data[MAX_PATH];
static wchar_t g_fixed_runtime[MAX_PATH];
static unsigned g_spinner_frame;

static BOOL locate_fixed_runtime(void)
{
    DWORD length = GetModuleFileNameW(NULL, g_fixed_runtime, MAX_PATH);
    if (!length || length >= MAX_PATH) return FALSE;
    WCHAR *slash = wcsrchr(g_fixed_runtime, L'\\');
    if (!slash) return FALSE;
    *slash = L'\0';
    if (wcscat_s(g_fixed_runtime, MAX_PATH, L"\\FixedRuntime") != 0) return FALSE;
    WCHAR browser[MAX_PATH];
    if (swprintf_s(browser, MAX_PATH, L"%ls\\msedgewebview2.exe", g_fixed_runtime) < 0) return FALSE;
    DWORD attributes = GetFileAttributesW(browser);
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

static void start_webview(void)
{
    if (!locate_fixed_runtime()) {
        MessageBoxW(g_hwnd, L"The KQPS offline browser files are missing or incomplete.\n\nPlease run the complete KQPS installer again.",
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
            if (swprintf_s(g_user_data, MAX_PATH, L"%ls\\WebView2", parent) >= 0) CreateDirectoryW(g_user_data, NULL);
        }
    }
    SetTimer(g_hwnd, LOADING_TIMER, 90, NULL);
    HRESULT hr = KQPS_WebView2_Initialize(g_hwnd, g_fixed_runtime, g_user_data[0] ? g_user_data : NULL);
    if (FAILED(hr)) {
        wchar_t message[256];
        swprintf_s(message, 256, L"KQPS could not start its bundled offline browser.\n\nError code: 0x%08lX", (unsigned long)hr);
        MessageBoxW(g_hwnd, message, L"KQPS startup error", MB_OK | MB_ICONERROR);
    }
}

static void paint_loading(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    if (KQPS_WebView2_IsPageReady()) { EndPaint(hwnd, &ps); return; }
    RECT client; GetClientRect(hwnd, &client);
    FillRect(dc, &client, (HBRUSH)(COLOR_WINDOW + 1));
    int cx = (client.left + client.right) / 2;
    int cy = (client.top + client.bottom) / 2;
    const COLORREF colors[8] = { RGB(21,101,192), RGB(30,136,229), RGB(0,150,136), RGB(67,160,71),
        RGB(251,140,0), RGB(229,57,53), RGB(142,36,170), RGB(21,101,192) };
    for (int i = 0; i < 8; ++i) {
        int angle = ((i + (int)g_spinner_frame) % 8);
        double radians = angle * 0.78539816339;
        int x = cx + (int)(cos(radians) * 23.0);
        int y = cy - (int)(sin(radians) * 23.0);
        HBRUSH brush = CreateSolidBrush(colors[i]);
        HBRUSH old = (HBRUSH)SelectObject(dc, brush);
        Ellipse(dc, x - 5, y - 5, x + 5, y + 5);
        SelectObject(dc, old); DeleteObject(brush);
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(70, 70, 70));
    HFONT font = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT old_font = (HFONT)SelectObject(dc, font);
    const wchar_t *label = L"Connecting to KQPS...";
    SIZE size; GetTextExtentPoint32W(dc, label, (int)wcslen(label), &size);
    TextOutW(dc, cx - size.cx / 2, cy + 48, label, (int)wcslen(label));
    SelectObject(dc, old_font); DeleteObject(font);
    EndPaint(hwnd, &ps);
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
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;
    case WM_TIMER:
        if (wparam == LOADING_TIMER) {
            if (KQPS_WebView2_IsPageReady()) KillTimer(hwnd, LOADING_TIMER);
            else { ++g_spinner_frame; InvalidateRect(hwnd, NULL, TRUE); }
        }
        KQPS_WebView2_HandleTimer(hwnd, (UINT_PTR)wparam);
        return 0;
    case WM_PAINT:
        paint_loading(hwnd);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, LOADING_TIMER);
        KQPS_WebView2_Close();
        CoUninitialize();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command)
{
    (void)previous; (void)command_line; (void)APP_VERSION;
    HRESULT com_hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(com_hr)) return 1;
    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc); wc.lpfnWndProc = window_proc; wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_KQPS));
    wc.hIconSm = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_KQPS), IMAGE_ICON, 16, 16, 0);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); wc.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&wc)) { CoUninitialize(); return 1; }
    HWND hwnd = CreateWindowExW(0, CLASS_NAME, APP_TITLE, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1180, 760, NULL, NULL, instance, NULL);
    if (!hwnd) { CoUninitialize(); return 1; }
    ShowWindow(hwnd, show_command); UpdateWindow(hwnd);
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    return (int)msg.wParam;
}
