#include <windows.h>
#include <wchar.h>
#include <wctype.h>
#include <wrl.h>
#include <WebView2.h>
#include "webview_bridge.h"

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

static const wchar_t *KQPS_URL = L"https://4ebwo9yw.basicdeploy.com/";
static const UINT_PTR RETRY_TIMER = 741;
static const int HEADER_HEIGHT = 64;
static ComPtr<ICoreWebView2Environment> g_environment;
static ComPtr<ICoreWebView2Controller> g_controller;
static ComPtr<ICoreWebView2> g_webview;
static HWND g_window;
static bool g_page_ready = false;
static bool g_check_pending = false;
static EventRegistrationToken g_navigation_token = {};

static void set_page_ready(bool ready)
{
    g_page_ready = ready;
    if (g_controller) g_controller->put_IsVisible(ready ? TRUE : FALSE);
    if (g_window) {
        if (ready) KillTimer(g_window, RETRY_TIMER);
        InvalidateRect(g_window, NULL, TRUE);
    }
}

extern "C" BOOL KQPS_WebView2_IsPageReady(void) { return g_page_ready ? TRUE : FALSE; }

static void show_error(HWND window, HRESULT error)
{
    wchar_t message[768];
    swprintf_s(message, 768, L"KQPS could not start the Windows WebView2 Runtime.\n\nMake sure Microsoft Edge WebView2 Runtime is installed on this PC, then reopen KQPS.\n\nStartup error: 0x%08lX",
        (unsigned long)error);
    MessageBoxW(window, message, L"KQPS startup error", MB_OK | MB_ICONERROR);
}

static void schedule_retry(void)
{
    set_page_ready(false);
    if (g_window) SetTimer(g_window, RETRY_TIMER, 1800, NULL);
}

static void inspect_loaded_page(void)
{
    if (!g_webview || g_check_pending) return;
    g_check_pending = true;
    g_webview->ExecuteScript(L"JSON.stringify((document.body && document.body.innerText) || '')",
        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [](HRESULT hr, LPCWSTR result) -> HRESULT {
                g_check_pending = false;
                if (FAILED(hr) || !result) { schedule_retry(); return S_OK; }
                wchar_t text[8192];
                wcsncpy_s(text, result, _TRUNCATE);
                for (wchar_t *p = text; *p; ++p) *p = (wchar_t)towlower(*p);
                if (wcsstr(text, L"waking up") || wcsstr(text, L"container is starting") ||
                    wcsstr(text, L"starting your container") || wcsstr(text, L"container is sleeping")) {
                    schedule_retry();
                } else {
                    set_page_ready(true);
                }
                return S_OK;
            }).Get());
}

static void navigate_to_portal(void)
{
    if (!g_webview) return;
    set_page_ready(false);
    HRESULT hr = g_webview->Navigate(KQPS_URL);
    if (FAILED(hr)) schedule_retry();
}

extern "C" void KQPS_WebView2_HandleTimer(HWND, UINT_PTR timer_id)
{
    if (timer_id == RETRY_TIMER) {
        KillTimer(g_window, RETRY_TIMER);
        navigate_to_portal();
    }
}

extern "C" HRESULT KQPS_WebView2_Initialize(HWND window, LPCWSTR runtime_folder, LPCWSTR user_data_folder)
{
    g_window = window;
    g_page_ready = false;
    return CreateCoreWebView2EnvironmentWithOptions(runtime_folder, user_data_folder, nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [window](HRESULT result, ICoreWebView2Environment *environment) -> HRESULT {
                if (FAILED(result) || !environment) { show_error(window, FAILED(result) ? result : E_FAIL); return S_OK; }
                g_environment = environment;
                return g_environment->CreateCoreWebView2Controller(window,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [window](HRESULT controller_result, ICoreWebView2Controller *controller) -> HRESULT {
                            if (FAILED(controller_result) || !controller) {
                                show_error(window, FAILED(controller_result) ? controller_result : E_FAIL); return S_OK;
                            }
                            g_controller = controller;
                            HRESULT hr = g_controller->get_CoreWebView2(&g_webview);
                            if (FAILED(hr) || !g_webview) { show_error(window, FAILED(hr) ? hr : E_FAIL); return S_OK; }
                            RECT bounds; GetClientRect(window, &bounds);
                            bounds.top += HEADER_HEIGHT;
                            g_controller->put_Bounds(bounds);
                            g_controller->put_IsVisible(FALSE);
                            g_webview->add_NavigationCompleted(
                                Callback<ICoreWebView2NavigationCompletedEventHandler>(
                                    [](ICoreWebView2 *, ICoreWebView2NavigationCompletedEventArgs *args) -> HRESULT {
                                        BOOL success = FALSE;
                                        if (args) args->get_IsSuccess(&success);
                                        if (!success) schedule_retry();
                                        else inspect_loaded_page();
                                        return S_OK;
                                    }).Get(), &g_navigation_token);
                            navigate_to_portal();
                            return S_OK;
                        }).Get());
            }).Get());
}

extern "C" void KQPS_WebView2_Resize(HWND window)
{
    if (g_controller) { RECT bounds; GetClientRect(window, &bounds); bounds.top += HEADER_HEIGHT; g_controller->put_Bounds(bounds); }
}

extern "C" void KQPS_WebView2_Close(void)
{
    if (g_window) KillTimer(g_window, RETRY_TIMER);
    if (g_controller) g_controller->Close();
    g_webview.Reset(); g_controller.Reset(); g_environment.Reset();
    g_page_ready = false; g_check_pending = false; g_window = NULL;
}
