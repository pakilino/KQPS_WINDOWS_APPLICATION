#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <wchar.h>

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.1.0"

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HFONT g_font = NULL;
static HFONT g_title_font = NULL;

static void draw_text(HWND hwnd, HDC dc, const wchar_t *value, int x, int y, HFONT font, COLORREF color)
{
    RECT rect = { x, y, 900, y + 34 };
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    HFONT old_font = (HFONT)SelectObject(dc, font);
    DrawTextW(dc, value, -1, &rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old_font);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message)
    {
    case WM_CREATE:
        g_font = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        g_title_font = CreateFontW(30, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT client;
        GetClientRect(hwnd, &client);

        HBRUSH background = CreateSolidBrush(RGB(247, 249, 252));
        FillRect(dc, &client, background);
        DeleteObject(background);

        RECT header = { 0, 0, client.right, 92 };
        HBRUSH header_brush = CreateSolidBrush(RGB(24, 55, 96));
        FillRect(dc, &header, header_brush);
        DeleteObject(header_brush);

        draw_text(hwnd, dc, L"KQPS", 28, 17, g_title_font, RGB(255, 255, 255));
        draw_text(hwnd, dc, L"Kabale Quality Primary School", 30, 54, g_font, RGB(224, 235, 248));

        draw_text(hwnd, dc, L"Windows application", 30, 126, g_title_font, RGB(30, 45, 65));
        draw_text(hwnd, dc, L"The native desktop foundation is ready.", 32, 174, g_font, RGB(75, 88, 105));
        draw_text(hwnd, dc, L"School modules and sign-in will connect to the existing KQPS server.", 32, 210, g_font, RGB(75, 88, 105));

        RECT panel = { 30, 270, client.right - 30, 360 };
        HBRUSH panel_brush = CreateSolidBrush(RGB(255, 255, 255));
        FillRect(dc, &panel, panel_brush);
        DeleteObject(panel_brush);
        FrameRect(dc, &panel, GetStockObject(WHITE_BRUSH));
        draw_text(hwnd, dc, L"Connection status: not checked yet", 48, 292, g_font, RGB(65, 78, 96));

        RECT footer = { 0, client.bottom - 42, client.right, client.bottom };
        HBRUSH footer_brush = CreateSolidBrush(RGB(238, 242, 247));
        FillRect(dc, &footer, footer_brush);
        DeleteObject(footer_brush);
        wchar_t footer_text[160];
        swprintf_s(footer_text, sizeof(footer_text) / sizeof(footer_text[0]), L"Version: %ls  |  Developed by EDITEK SOLUTIONS", APP_VERSION);
        draw_text(hwnd, dc, footer_text, 24, client.bottom - 38, g_font, RGB(90, 101, 116));

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        if (g_title_font) DeleteObject(g_title_font);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command)
{
    (void)previous;
    (void)command_line;

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;

    if (!RegisterClassExW(&wc))
        return 1;

    HWND hwnd = CreateWindowExW(0, CLASS_NAME, APP_TITLE,
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1040, 680,
        NULL, NULL, instance, NULL);
    if (!hwnd)
        return 1;

    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
