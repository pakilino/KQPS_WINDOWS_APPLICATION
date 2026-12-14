#include <windows.h>
#include <wchar.h>
#include <wrl.h>
#include <WebView2.h>
#include "webview_bridge.h"

using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

static const wchar_t *KQPS_URL = L"https://4ebwo9yw.basicdeploy.com/";
static ComPtr<ICoreWebView2Environment> g_environment;
static ComPtr<ICoreWebView2Controller> g_controller;
static ComPtr<ICoreWebView2> g_webview;

extern "C" BOOL KQPS_WebView2_IsRuntimeAvailable(void)
{
    LPWSTR version = nullptr;
    HRESULT hr = GetAvailableCoreWebView2BrowserVersionString(nullptr, &version);
    BOOL available = SUCCEEDED(hr) && version != nullptr && version[0] != L'\\0';
    if (version) CoTaskMemFree(version);
    return available;
}

static void show_error(HWND window, HRESULT error)
{
    wchar_t message[768];
    swprintf_s(message, 768,
        L"KQPS could not create its embedded web view.\n\n"
        L"WebView2 returned an error during startup.\n"
        L"Error code: 0x%08lX",
        (unsigned long)error);
    MessageBoxW(window, message, L"KQPS startup error", MB_OK | MB_ICONERROR);
}

extern "C" HRESULT KQPS_WebView2_Initialize(HWND window, LPCWSTR runtime_folder, LPCWSTR user_data_folder)
{
    return CreateCoreWebView2EnvironmentWithOptions(
        runtime_folder, user_data_folder, nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [window](HRESULT result, ICoreWebView2Environment *environment) -> HRESULT {
                if (FAILED(result) || !environment) {
                    show_error(window, FAILED(result) ? result : E_FAIL);
                    return S_OK;
                }
                g_environment = environment;
                return g_environment->CreateCoreWebView2Controller(
                    window,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [window](HRESULT controller_result, ICoreWebView2Controller *controller) -> HRESULT {
                            if (FAILED(controller_result) || !controller) {
                                show_error(window, FAILED(controller_result) ? controller_result : E_FAIL);
                                return S_OK;
                            }
                            g_controller = controller;
                            HRESULT hr = g_controller->get_CoreWebView2(&g_webview);
                            if (FAILED(hr) || !g_webview) {
                                show_error(window, FAILED(hr) ? hr : E_FAIL);
                                return S_OK;
                            }
                            RECT bounds;
                            GetClientRect(window, &bounds);
                            g_controller->put_Bounds(bounds);
                            g_controller->put_IsVisible(TRUE);
                            hr = g_webview->Navigate(KQPS_URL);
                            if (FAILED(hr)) show_error(window, hr);
                            return S_OK;
                        }).Get());
            }).Get());
}

extern "C" void KQPS_WebView2_Resize(HWND window)
{
    if (g_controller) {
        RECT bounds;
        GetClientRect(window, &bounds);
        g_controller->put_Bounds(bounds);
    }
}

extern "C" void KQPS_WebView2_Close(void)
{
    if (g_controller) g_controller->Close();
    g_webview.Reset();
    g_controller.Reset();
    g_environment.Reset();
}
