#ifndef KQPS_WEBVIEW_BRIDGE_H
#define KQPS_WEBVIEW_BRIDGE_H
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
BOOL KQPS_WebView2_IsRuntimeAvailable(void);
BOOL KQPS_WebView2_IsPageReady(void);
HRESULT KQPS_WebView2_Initialize(HWND window, LPCWSTR runtime_folder, LPCWSTR user_data_folder);
void KQPS_WebView2_Resize(HWND window);
void KQPS_WebView2_HandleTimer(HWND window, UINT_PTR timer_id);
void KQPS_WebView2_Close(void);
#ifdef __cplusplus
}
#endif
#endif
