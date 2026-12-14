#include <windows.h>
#include <sciter-x-api.h>
#include "sciter_bridge.h"

static const wchar_t *KQPS_PORTAL_URL = L"https://4ebwo9yw.basicdeploy.com/";
static HWND g_sciter_view = NULL;

extern "C" BOOL KQPS_Sciter_Initialize(HWND parent)
{
    const wchar_t *class_name = SciterClassName();
    if (!class_name || !class_name[0])
        return FALSE;

    HINSTANCE instance = GetModuleHandleW(NULL);
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = SciterProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = class_name;

    WNDCLASSEXW existing = {};
    existing.cbSize = sizeof(existing);
    if (!GetClassInfoExW(instance, class_name, &existing)) {
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return FALSE;
    }

    RECT bounds = {};
    if (!GetClientRect(parent, &bounds))
        return FALSE;

    g_sciter_view = CreateWindowExW(
        0, class_name, L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
        0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top,
        parent, NULL, instance, NULL);

    if (!g_sciter_view)
        return FALSE;

    if (!SciterLoadFile(g_sciter_view, KQPS_PORTAL_URL)) {
        DestroyWindow(g_sciter_view);
        g_sciter_view = NULL;
        return FALSE;
    }
    return TRUE;
}

extern "C" void KQPS_Sciter_Resize(HWND parent)
{
    if (!g_sciter_view)
        return;
    RECT bounds = {};
    if (GetClientRect(parent, &bounds)) {
        MoveWindow(g_sciter_view, 0, 0,
            bounds.right - bounds.left, bounds.bottom - bounds.top, TRUE);
    }
}

extern "C" void KQPS_Sciter_Close(void)
{
    if (g_sciter_view && IsWindow(g_sciter_view))
        DestroyWindow(g_sciter_view);
    g_sciter_view = NULL;
}
