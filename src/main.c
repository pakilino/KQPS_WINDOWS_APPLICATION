#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#define COBJMACROS
#define CINTERFACE
#include <windows.h>
#include <shlobj.h>
#include <wchar.h>
#include <WebView2.h>

#define APP_TITLE L"KQPS"
#define APP_VERSION L"0.2.0"
#define KQPS_URL L"https://4ebwo9yw.basicdeploy.com/"

static const wchar_t *CLASS_NAME = L"KQPSMainWindow";
static HWND g_hwnd;
static ICoreWebView2Environment *g_environment;
static ICoreWebView2Controller *g_controller;
static ICoreWebView2 *g_webview;
static wchar_t g_user_data[MAX_PATH];

typedef struct EnvHandler {
    ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler iface;
    LONG refs;
} EnvHandler;

typedef struct ControllerHandler {
    ICoreWebView2CreateCoreWebView2ControllerCompletedHandler iface;
    LONG refs;
} ControllerHandler;

static HRESULT STDMETHODCALLTYPE env_query(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self, REFIID iid, void **object);
static ULONG STDMETHODCALLTYPE env_addref(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self);
static ULONG STDMETHODCALLTYPE env_release(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self);
static HRESULT STDMETHODCALLTYPE env_invoke(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self, HRESULT error, ICoreWebView2Environment *environment);
static HRESULT STDMETHODCALLTYPE controller_query(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self, REFIID iid, void **object);
static ULONG STDMETHODCALLTYPE controller_addref(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self);
static ULONG STDMETHODCALLTYPE controller_release(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self);
static HRESULT STDMETHODCALLTYPE controller_invoke(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self, HRESULT error, ICoreWebView2Controller *controller);

static const ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandlerVtbl ENV_VTBL = {
    env_query, env_addref, env_release, env_invoke
};
static const ICoreWebView2CreateCoreWebView2ControllerCompletedHandlerVtbl CONTROLLER_VTBL = {
    controller_query, controller_addref, controller_release, controller_invoke
};
static EnvHandler g_env_handler = { { &ENV_VTBL }, 1 };
static ControllerHandler g_controller_handler = { { &CONTROLLER_VTBL }, 1 };

static HRESULT STDMETHODCALLTYPE env_query(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self, REFIID iid, void **object)
{
    if (!object) return E_POINTER;
    *object = NULL;
    if (IsEqualIID(iid, &IID_IUnknown) || IsEqualIID(iid, &IID_ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler)) {
        *object = self;
        env_addref(self);
        return S_OK;
    }
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE env_addref(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self)
{
    return (ULONG)InterlockedIncrement(&((EnvHandler *)self)->refs);
}
static ULONG STDMETHODCALLTYPE env_release(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self)
{
    LONG value = InterlockedDecrement(&((EnvHandler *)self)->refs);
    return value < 0 ? 0u : (ULONG)value;
}
static HRESULT STDMETHODCALLTYPE controller_query(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self, REFIID iid, void **object)
{
    if (!object) return E_POINTER;
    *object = NULL;
    if (IsEqualIID(iid, &IID_IUnknown) || IsEqualIID(iid, &IID_ICoreWebView2CreateCoreWebView2ControllerCompletedHandler)) {
        *object = self;
        controller_addref(self);
        return S_OK;
    }
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE controller_addref(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self)
{
    return (ULONG)InterlockedIncrement(&((ControllerHandler *)self)->refs);
}
static ULONG STDMETHODCALLTYPE controller_release(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self)
{
    LONG value = InterlockedDecrement(&((ControllerHandler *)self)->refs);
    return value < 0 ? 0u : (ULONG)value;
}

static void show_webview_error(HRESULT error)
{
    wchar_t message[512];
    swprintf_s(message, 512,
        L"KQPS could not start its embedded browser.\n\n"
        L"Please install or update the Microsoft Edge WebView2 Runtime, then reopen KQPS.\n"
        L"Error code: 0x%08lX", (unsigned long)error);
    MessageBoxW(g_hwnd, message, L"KQPS connection", MB_OK | MB_ICONERROR);
}

static HRESULT STDMETHODCALLTYPE env_invoke(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self, HRESULT error, ICoreWebView2Environment *environment)
{
    (void)self;
    if (FAILED(error) || !environment) {
        show_webview_error(FAILED(error) ? error : E_FAIL);
        return S_OK;
    }
    g_environment = environment;
    ICoreWebView2Environment_AddRef(g_environment);
    HRESULT hr = ICoreWebView2Environment_CreateCoreWebView2Controller(
        g_environment, g_hwnd, &g_controller_handler.iface);
    if (FAILED(hr)) show_webview_error(hr);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE controller_invoke(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self, HRESULT error, ICoreWebView2Controller *controller)
{
    (void)self;
    if (FAILED(error) || !controller) {
        show_webview_error(FAILED(error) ? error : E_FAIL);
        return S_OK;
    }
    g_controller = controller;
    ICoreWebView2Controller_AddRef(g_controller);
    HRESULT hr = ICoreWebView2Controller_get_CoreWebView2(g_controller, &g_webview);
    if (FAILED(hr) || !g_webview) {
        show_webview_error(FAILED(hr) ? hr : E_FAIL);
        return S_OK;
    }
    RECT bounds;
    GetClientRect(g_hwnd, &bounds);
    ICoreWebView2Controller_put_Bounds(g_controller, bounds);
    ICoreWebView2Controller_put_IsVisible(g_controller, TRUE);
    hr = ICoreWebView2_Navigate(g_webview, KQPS_URL);
    if (FAILED(hr)) show_webview_error(hr);
    return S_OK;
}

static void start_webview(void)
{
    PWSTR local_app_data = NULL;
    HRESULT hr = SHGetKnownFolderPath(&FOLDERID_LocalAppData, KF_FLAG_CREATE, NULL, &local_app_data);
    if (SUCCEEDED(hr) && local_app_data) {
        swprintf_s(g_user_data, MAX_PATH, L"%ls\\KQPS\\WebView2", local_app_data);
        CreateDirectoryW(g_user_data, NULL);
        wchar_t parent[MAX_PATH];
        swprintf_s(parent, MAX_PATH, L"%ls\\KQPS", local_app_data);
        CreateDirectoryW(parent, NULL);
        CoTaskMemFree(local_app_data);
    }
    hr = CreateCoreWebView2EnvironmentWithOptions(NULL,
        g_user_data[0] ? g_user_data : NULL, NULL, &g_env_handler.iface);
    if (FAILED(hr)) show_webview_error(hr);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE:
        g_hwnd = hwnd;
        start_webview();
        return 0;
    case WM_SIZE:
        if (g_controller) {
            RECT bounds;
            GetClientRect(hwnd, &bounds);
            ICoreWebView2Controller_put_Bounds(g_controller, bounds);
        }
        return 0;
    case WM_DESTROY:
        if (g_webview) ICoreWebView2_Release(g_webview);
        if (g_controller) {
            ICoreWebView2Controller_Close(g_controller);
            ICoreWebView2Controller_Release(g_controller);
        }
        if (g_environment) ICoreWebView2Environment_Release(g_environment);
        CoUninitialize();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR command_line, int show_command)
{
    (void)previous;
    (void)command_line;
    HRESULT com_hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(com_hr) && com_hr != RPC_E_CHANGED_MODE) return 1;

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = CLASS_NAME;
    if (!RegisterClassExW(&wc)) {
        CoUninitialize();
        return 1;
    }

    HWND hwnd = CreateWindowExW(0, CLASS_NAME, APP_TITLE,
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1180, 760,
        NULL, NULL, instance, NULL);
    if (!hwnd) {
        CoUninitialize();
        return 1;
    }
    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
