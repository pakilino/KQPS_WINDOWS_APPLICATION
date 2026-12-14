#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <wininet.h>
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

BOOL KQPS_Sciter_Initialize(HWND parent, WCHAR *error, DWORD error_chars, BOOL load_portal)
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
        set_error(error, error_chars, L"The Sciter DLL returned an invalid API table.", 0);
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }
    _SAPI(sciter_api);

    if (!sciter_api->SciterCreateWindow) {
        set_error(error, error_chars,
            L"The Sciter runtime loaded, but its child-window creation function is unavailable.",
            0);
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }

    RECT bounds = {};
    if (!GetClientRect(parent, &bounds)) {
        set_error(error, error_chars, L"Could not determine the KQPS window size.", GetLastError());
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }

    // Let Sciter create and initialise its own native child window.
    g_sciter_view = (HWND)sciter_api->SciterCreateWindow(
        SW_CHILD, &bounds, NULL, NULL, parent);

    if (!g_sciter_view) {
        set_error(error, error_chars, L"Sciter could not create its embedded child window.", GetLastError());
        FreeLibrary(g_sciter_module);
        g_sciter_module = NULL;
        return FALSE;
    }

    if (load_portal && !SciterLoadFile(g_sciter_view, KQPS_PORTAL_URL)) {
        set_error(error, error_chars,
            L"The Sciter view started, but SciterLoadFile could not open the KQPS portal URL. Check internet access and try again.",
            0);
        KQPS_Sciter_Close();
        return FALSE;
    }
    return TRUE;
}


static void append_smoke_log(const WCHAR *message)
{
    WCHAR path[MAX_PATH] = {};
    DWORD n = GetModuleFileNameW(NULL, path, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    WCHAR *slash = wcsrchr(path, L'\\');
    if (!slash) return;
    *(slash + 1) = L'\0';
    if (wcscat_s(path, MAX_PATH, L"sciter-smoke-test.log") != 0) return;
    HANDLE file = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ, NULL,
        OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(file, message, (DWORD)(wcslen(message) * sizeof(WCHAR)), &written, NULL);
    CloseHandle(file);
}

static UINT SC_CALLBACK sciter_diagnostic_callback(
    LPSCITER_CALLBACK_NOTIFICATION notification, LPVOID)
{
    if (!notification) return 0;
    if (notification->code == SC_LOAD_DATA) {
        LPSCN_LOAD_DATA loading = (LPSCN_LOAD_DATA)notification;
        WCHAR line[768];
        _snwprintf_s(line, 768, _TRUNCATE, L"SC_LOAD_DATA url=%s\r\n",
            loading->uri ? loading->uri : L"(null)");
        append_smoke_log(line);
    } else if (notification->code == SC_DATA_LOADED) {
        LPSCN_DATA_LOADED loaded = (LPSCN_DATA_LOADED)notification;
        WCHAR line[768];
        _snwprintf_s(line, 768, _TRUNCATE,
            L"SC_DATA_LOADED status=%u bytes=%u url=%s\r\n",
            loaded->status, loaded->dataSize,
            loaded->uri ? loaded->uri : L"(null)");
        append_smoke_log(line);
    }
    return 0;
}

static LRESULT CALLBACK smoke_parent_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

static void run_wininet_probe(void)
{
    HINTERNET session = InternetOpenW(L"KQPS connectivity diagnostic",
        INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!session) {
        WCHAR line[256];
        _snwprintf_s(line, 256, _TRUNCATE,
            L"WININET InternetOpen failed error=%lu\r\n", GetLastError());
        append_smoke_log(line);
        return;
    }

    HINTERNET request = InternetOpenUrlW(session, KQPS_PORTAL_URL, NULL, 0,
        INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE,
        0);
    if (!request) {
        WCHAR line[256];
        _snwprintf_s(line, 256, _TRUNCATE,
            L"WININET InternetOpenUrl failed error=%lu\r\n", GetLastError());
        append_smoke_log(line);
        InternetCloseHandle(session);
        return;
    }

    DWORD status = 0;
    DWORD status_size = sizeof(status);
    if (HttpQueryInfoW(request, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER,
        &status, &status_size, NULL)) {
        WCHAR line[256];
        _snwprintf_s(line, 256, _TRUNCATE,
            L"WININET HTTPS request succeeded HTTP status=%lu\r\n", status);
        append_smoke_log(line);
    } else {
        WCHAR line[256];
        _snwprintf_s(line, 256, _TRUNCATE,
            L"WININET HTTPS response status query failed error=%lu\r\n", GetLastError());
        append_smoke_log(line);
    }
    InternetCloseHandle(request);
    InternetCloseHandle(session);
}

BOOL KQPS_Sciter_SmokeTest(WCHAR *error, DWORD error_chars)
{
    static const wchar_t parent_class[] = L"KQPSSmokeTestParent";
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = smoke_parent_proc;
    wc.hInstance = GetModuleHandleW(NULL);
    wc.lpszClassName = parent_class;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        set_error(error, error_chars, L"Smoke test could not register its hidden parent window.", GetLastError());
        return FALSE;
    }

    HWND parent = CreateWindowExW(0, parent_class, L"", WS_OVERLAPPED,
        0, 0, 640, 480, NULL, NULL, wc.hInstance, NULL);
    if (!parent) {
        set_error(error, error_chars, L"Smoke test could not create its hidden parent window.", GetLastError());
        return FALSE;
    }

    BOOL ok = KQPS_Sciter_Initialize(parent, error, error_chars, FALSE);
    if (ok) {
        run_wininet_probe();
        SciterSetCallback(g_sciter_view, sciter_diagnostic_callback, NULL);
        append_smoke_log(L"Starting SciterLoadFile for KQPS HTTPS portal.\r\n");
        if (!SciterLoadFile(g_sciter_view, KQPS_PORTAL_URL)) {
            set_error(error, error_chars,
                L"SciterLoadFile immediately rejected the KQPS HTTPS portal URL. The callback log will show whether Sciter began any request.",
                GetLastError());
            ok = FALSE;
        } else {
            append_smoke_log(L"SciterLoadFile accepted the URL; processing messages for 15 seconds.\r\n");
            DWORD started = GetTickCount();
            MSG msg;
            while (GetTickCount() - started < 15000) {
                while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
                    TranslateMessage(&msg);
                    DispatchMessageW(&msg);
                }
                Sleep(10);
            }
            append_smoke_log(L"Sciter message-pump test finished.\r\n");
        }
    }
    KQPS_Sciter_Close();
    DestroyWindow(parent);
    return ok;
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
