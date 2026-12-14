#ifndef KQPS_SCITER_BRIDGE_H
#define KQPS_SCITER_BRIDGE_H
#include <windows.h>
#ifdef __cplusplus
extern "C" {
#endif
BOOL KQPS_Sciter_Initialize(HWND parent, WCHAR *error, DWORD error_chars);
void KQPS_Sciter_Resize(HWND parent);
void KQPS_Sciter_Close(void);
#ifdef __cplusplus
}
#endif
#endif
