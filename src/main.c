#include <windows.h>
#include <objbase.h>
#include <wchar.h>
#include <wctype.h>
#include <math.h>
#include "webview_bridge.h"

#define APP_TITLE L"KABALE QUALITY PRIMARY SCHOOL MANAGEMENT SYSTEM"
#define APP_VERSION L"0.8.2"
#define IDI_KQPS 101
#define LOADING_TIMER 742
#define HEADER_HEIGHT 64

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HWND g_hwnd;
static wchar_t g_user_data[MAX_PATH];
static wchar_t g_fixed_runtime[MAX_PATH];
static unsigned g_spinner_frame;
static HICON g_header_icon;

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
    SetTimer(g_hwnd, LOADING_TIMER, 35, NULL);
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
    RECT client; GetClientRect(hwnd, &client);

    RECT header = { client.left, client.top, client.right, client.top + HEADER_HEIGHT };
    // White application toolbar; use the same IDI_KQPS resource as the
    // Windows launcher icon so the branding is identical in both places.
    HBRUSH header_brush = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(dc, &header, header_brush);
    DeleteObject(header_brush);
    HPEN divider_pen = CreatePen(PS_SOLID, 1, RGB(225, 230, 236));
    HPEN previous_pen = (HPEN)SelectObject(dc, divider_pen);
    MoveToEx(dc, header.left, header.bottom - 1, NULL);
    LineTo(dc, header.right, header.bottom - 1);
    SelectObject(dc, previous_pen);
    DeleteObject(divider_pen);

    if (g_header_icon) {
        DrawIconEx(dc, 18, 16, g_header_icon, 32, 32, 0, NULL, DI_NORMAL);
    }
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(22, 54, 92));
    RECT title_rect = { 64, 0, client.right - 16, HEADER_HEIGHT };
    // Fit the complete application name into the toolbar; never replace its
    // ending with an ellipsis. The window also enforces a sensible minimum width.
    HFONT header_font = NULL;
    HFONT previous_font = NULL;
    for (int font_size = 19; font_size >= 12; --font_size) {
        header_font = CreateFontW(font_size, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH, L"Segoe UI");
        previous_font = (HFONT)SelectObject(dc, header_font);
        SIZE title_size = { 0, 0 };
        GetTextExtentPoint32W(dc, APP_TITLE, (int)wcslen(APP_TITLE), &title_size);
        if (title_size.cx <= title_rect.right - title_rect.left) break;
        SelectObject(dc, previous_font);
        DeleteObject(header_font);
        header_font = NULL;
    }
    if (header_font) {
        DrawTextW(dc, APP_TITLE, -1, &title_rect, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
        SelectObject(dc, previous_font);
        DeleteObject(header_font);
    }

    if (!KQPS_WebView2_IsPageReady()) {
        RECT content = { client.left, HEADER_HEIGHT, client.right, client.bottom };
        FillRect(dc, &content, (HBRUSH)(COLOR_WINDOW + 1));
        int cx = (client.left + client.right) / 2;
        int cy = (HEADER_HEIGHT + client.bottom) / 2;
        const COLORREF colors[8] = {
            RGB(229, 57, 53), RGB(251, 140, 0), RGB(253, 216, 53), RGB(67, 160, 71),
            RGB(0, 150, 136), RGB(30, 136, 229), RGB(57, 73, 171), RGB(142, 36, 170)
        };
        for (int i = 0; i < 8; ++i) {
            int position = (i + (int)g_spinner_frame) % 8;
            double radians = position * 0.78539816339;
            int x = cx + (int)(cos(radians) * 23.0);
            int y = cy - (int)(sin(radians) * 23.0);
            HBRUSH brush = CreateSolidBrush(colors[i]);
            HBRUSH old_brush = (HBRUSH)SelectObject(dc, brush);
            Ellipse(dc, x - 5, y - 5, x + 5, y + 5);
            SelectObject(dc, old_brush);
            DeleteObject(brush);
        }
        SetTextColor(dc, RGB(70, 70, 70));
        HFONT loading_font = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
            DEFAULT_PITCH, L"Segoe UI");
        previous_font = (HFONT)SelectObject(dc, loading_font);
        const wchar_t *label = L"Connecting to KQPS...";
        SIZE size; GetTextExtentPoint32W(dc, label, (int)wcslen(label), &size);
        TextOutW(dc, cx - size.cx / 2, cy + 48, label, (int)wcslen(label));
        SelectObject(dc, previous_font);
        DeleteObject(loading_font);
    }
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_GETMINMAXINFO: {
        MINMAXINFO *limits = (MINMAXINFO *)lparam;
        // Keep enough horizontal room for the full toolbar title and icon.
        limits->ptMinTrackSize.x = 900;
        limits->ptMinTrackSize.y = 500;
        return 0;
    }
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
        if (g_header_icon) { DestroyIcon(g_header_icon); g_header_icon = NULL; }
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
    wc.hIconSm = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_KQPS), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
    g_header_icon = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_KQPS), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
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
