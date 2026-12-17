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

static const wchar_t *KQPS_NAV_HELP_SCRIPT = LR"JS(
(() => {
  if (window !== window.top || window.__kqpsNavHelpInstalled) return;
  window.__kqpsNavHelpInstalled = true;

  const descriptions = {
    dashboard: "View the school's summary, important activities and management information.",
    students: "Find learner records and manage student information.",
    learners: "Find learner records and manage student information.",
    classes: "View classes, class lists and class-related assignments.",
    attendance: "Record, review and monitor learner attendance.",
    assessments: "Manage tests, assessments and examination activities.",
    "assessments & reports": "Manage learner assessments and access academic reports.",
    "weekly tests": "Create, manage and review weekly tests and their results.",
    results: "Enter, review, analyse and publish learner results.",
    reports: "Generate and view academic, financial and administrative reports.",
    finance: "Manage school fees, balances, receipts and financial records.",
    fees: "View learner fee balances, invoices and payment records.",
    payments: "Review and reconcile payments and transaction records.",
    staff: "View and manage teacher and staff information.",
    teachers: "Manage teacher information, assignments and class responsibilities.",
    subjects: "Manage academic subjects and subject allocations.",
    "academic subjects": "View and manage subjects offered by the school.",
    timetable: "View and manage class and teacher timetables.",
    admissions: "Register new learners and manage admission records.",
    parents: "View parent or guardian information and communication records.",
    settings: "Configure available system preferences and administrative options.",
    "school settings": "Manage the school's configuration and core information.",
    library: "Manage library books, borrowing and returns.",
    inventory: "Track school supplies, stock and inventory records.",
    "student registration": "Register new learners and maintain admission information.",
    "class teachers": "Access class-teacher tools for learner records, attendance and class oversight."
  };

  const clean = value => (value || "").replace(/\s+/g, " ").trim();
  const getLabel = el => clean(el.getAttribute("aria-label") || el.innerText || el.textContent || el.getAttribute("title")).slice(0, 90);
  const describe = el => {
    const label = getLabel(el);
    const key = label.toLowerCase().replace(/[›»]+$/g, "").trim();
    if (descriptions[key]) return descriptions[key];
    const supplied = clean(el.getAttribute("aria-description") || el.getAttribute("data-description") || el.getAttribute("data-tooltip"));
    if (supplied && !/^https?:\/\//i.test(supplied)) return supplied;
    const title = clean(el.getAttribute("title"));
    if (title && !/^https?:\/\//i.test(title) && !/^(https?:\/\/|www\.)/i.test(title)) return title;
    if (!label) return "Open this navigation option.";
    return "Open the " + label + " area to view its available options and related information.";
  };

  const selector = "nav a, nav button, aside a, aside button, [role='navigation'] a, [role='navigation'] button, [role='menu'] [role='menuitem'], [role='menubar'] [role='menuitem'], .sidebar a, .sidebar button, .navigation a, .navigation button, .nav-menu a, .nav-menu button";
  let tooltip;
  let active;

  const ensureTooltip = () => {
    if (tooltip) return tooltip;
    tooltip = document.createElement("div");
    tooltip.id = "kqps-navigation-help";
    tooltip.setAttribute("role", "tooltip");
    Object.assign(tooltip.style, {
      position: "fixed", zIndex: "2147483647", display: "none",
      maxWidth: "300px", padding: "9px 12px", borderRadius: "6px",
      background: "#172b45", color: "#fff", font: "13px/1.45 Segoe UI, Arial, sans-serif",
      boxShadow: "0 4px 14px rgba(0,0,0,.24)", pointerEvents: "none",
      whiteSpace: "normal"
    });
    document.documentElement.appendChild(tooltip);
    return tooltip;
  };

  const show = (el, x, y) => {
    if (!el || !el.matches(selector)) return;
    const tip = ensureTooltip();
    active = el;
    tip.textContent = describe(el);
    tip.style.display = "block";
    const rect = el.getBoundingClientRect();
    const left = Math.max(8, Math.min((x == null ? rect.left : x) + 12, window.innerWidth - 316));
    const top = Math.max(8, Math.min((y == null ? rect.bottom : y) + 8, window.innerHeight - 90));
    tip.style.left = left + "px";
    tip.style.top = top + "px";
  };
  const hide = () => {
    if (tooltip) tooltip.style.display = "none";
    active = null;
  };

  document.addEventListener("pointerover", e => {
    const el = e.target && e.target.closest ? e.target.closest(selector) : null;
    if (el) show(el, e.clientX, e.clientY);
  }, true);
  document.addEventListener("pointermove", e => {
    if (active && tooltip && tooltip.style.display !== "none") {
      const left = Math.max(8, Math.min(e.clientX + 12, window.innerWidth - 316));
      const top = Math.max(8, Math.min(e.clientY + 14, window.innerHeight - 90));
      tooltip.style.left = left + "px";
      tooltip.style.top = top + "px";
    }
  }, true);
  document.addEventListener("pointerout", e => {
    if (active && (!e.relatedTarget || !active.contains(e.relatedTarget))) hide();
  }, true);
  document.addEventListener("focusin", e => {
    const el = e.target && e.target.closest ? e.target.closest(selector) : null;
    if (el) show(el);
  }, true);
  document.addEventListener("focusout", hide, true);
  document.addEventListener("click", hide, true);
  document.addEventListener("touchstart", e => {
    const el = e.target && e.target.closest ? e.target.closest(selector) : null;
    if (el) show(el);
    else hide();
  }, {capture:true, passive:true});
  window.addEventListener("scroll", hide, true);
})();
)JS";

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

                            // Hide WebView2's browser-style status bar so hovered links never expose URLs.
                            ComPtr<ICoreWebView2Settings> settings;
                            if (SUCCEEDED(g_webview->get_Settings(&settings)) && settings) {
                                settings->put_IsStatusBarEnabled(FALSE);
                            }

                            // Add helpful navigation descriptions before the portal's scripts and UI load.
                            g_webview->AddScriptToExecuteOnDocumentCreated(KQPS_NAV_HELP_SCRIPT, nullptr);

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
