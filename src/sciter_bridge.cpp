#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <sciter-x-api.h>
#include "sciter_bridge.h"

static const wchar_t *KQPS_PORTAL_URL = L"https://4ebwo9yw.basicdeploy.com/";
static HWND g_sciter_view = NULL;
static HMODULE g_sciter_module = NULL;

static void set_error(WCHAR *buffer, DWORD capacity, const WCHAR *stage, DWORD code)
{
    WCHAR detail[256] = L"";
    if (code != 0) {
        FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL, code, 0, detail, (DWORD)(sizeof(detail) / sizeof(detail[0])), NULL);
    }
    if (detail[0])
        _snwprintf_s(buffer, capacity, _TRUNCATE, L"%s\nWindows error %lu: %s", stage, code, detail);
    else
        _snwprintf_s(buffer, capacity, _TRUNCATE, L"%s", stage);
}

BOOL KQPS_Sciter_Initialize(HWND parent, WCHAR *error, DWORD error_chars)
{
    if (error && error_chars) error[0] = L'\0';

    WCHAR module_path[MAX_PATH] = {};
    DWORD path_len = GetModuleFileNameW(NULL, module_path, MAX_PATH);
    if (path_len == 0 || path_len >= MAX_PATH) {
        set_error(error, error_chars, L"Could not determine the KQPS application folder.", GetLastError());
        return FALSE;
    }
    WCHAR *separator = wcsrchr(module_path, L'\\');
    if (!separator) {
        set_error(error, error_chars, L"Could not locate the KQPS application folder.", 0);
        return FALSE;
    }
    *(separator + 1) = L'\0';
    if (wcscat_s(module_path, MAX_PATH, L"sciter.dll") != 0) {
        set_error(error, error_chars, L"The Sciter runtime path is too long.", 0);
        return FALSE;
    }

    g_sciter_module = LoadLibraryW(module_path);
    if (!g_sciter_module) {
        set_error(error, error_chars,
            L"Windows could not load sciter.dll beside KQPS.exe. Check that you extracted the matching x86 or x64 package.",
            GetLastError());
        return FALSE;
    }

    // Bind Sciter's API table to the exact DLL loaded from beside KQPS.exe.
    // The SDK's default SAPI() lookup uses LoadLibrary("sciter.dll") and can
    // otherwise resolve a different copy or terminate the process before our
    // startup diagnostics can run.
    SciterAPI_ptr get_sciter_api =
        reinterpret_cast<SciterAPI_ptr>(GetProcAddress(g_sciter_module, "SciterAPI"));
    if (!get_sciter_api) {
        set_error(error, error_chars,
            L"The Sciter DLL loaded, but its SciterAPI entry point is missing.",
            GetLastError());
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }

    ISciterAPI *sciter_api = get_sciter_api();
    if (!sciter_api) {
        set_error(error, error_chars,
            L"The Sciter DLL returned an invalid API table.",
            0);
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }
    _SAPI(sciter_api);

    const wchar_t *class_name = SciterClassName();
    if (!class_name || !class_name[0]) {
        set_error(error, error_chars, L"The Sciter runtime loaded, but did not provide its window class.", 0);
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }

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
        if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            set_error(error, error_chars, L"Sciter could not register its Windows view class.", GetLastError());
            FreeLibrary(g_sciter_module);
            g_sciter_module = NULL;
            return FALSE;
        }
    }

    RECT bounds = {};
    if (!GetClientRect(parent, &bounds)) {
        set_error(error, error_chars, L"Could not determine the KQPS window size.", GetLastError());
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }

    g_sciter_view = CreateWindowExW(0, class_name, L"",
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
        0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top,
        parent, NULL, instance, NULL);

    if (!g_sciter_view) {
        set_error(error, error_chars, L"Windows could not create the embedded Sciter view.", GetLastError());
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }

    if (!SciterLoadFile(g_sciter_view, KQPS_PORTAL_URL)) {
        set_error(error, error_chars,
            L"The Sciter view started, but SciterLoadFile could not open the KQPS portal URL. Check internet access and try again.",
            0);
        DestroyWindow(g_sciter_view);
        g_sciter_view = NULL;
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }
    return TRUE;
}

void KQPS_Sciter_Resize(HWND parent)
{
    if (!g_sciter_view) return;
    RECT bounds = {};
    if (GetClientRect(parent, &bounds))
        MoveWindow(g_sciter_view, 0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top, TRUE);
}

void KQPS_Sciter_Close(void)
{
    if (g_sciter_view && IsWindow(g_sciter_view)) DestroyWindow(g_sciter_view);
    g_sciter_view = NULL;
    if (g_sciter_module) {
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
    }
}
