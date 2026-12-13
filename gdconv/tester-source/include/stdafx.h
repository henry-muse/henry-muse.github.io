#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
typedef int BOOL;
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef char TCHAR;
typedef void* HWND;
typedef void* HINSTANCE;
typedef void* HMENU;
typedef void* HACCEL;
typedef void* HCURSOR;
typedef void* HKEY;
struct POINT { long x; long y; };
struct RECT { long left; long top; long right; long bottom; };
struct DIMOUSESTATE2 { long lX,lY,lZ; unsigned char rgbButtons[8]; long rgIX,rgIY,rgIZ; };
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#define __forceinline inline
#define __fastcall
#define __cdecl
#define _T(x) x
#define ZeroMemory(p,n) std::memset((p),0,(n))
