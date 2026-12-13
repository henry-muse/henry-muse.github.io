#pragma once
#include "stdafx.h"
#include <set>
#define SAMPLING_RATE 48000
#define DISABLE_ALL_FILTERS 1
#define SUPPORT_STEREO 0
/* ENABLE_DEBUGGER intentionally omitted for the stripped web port. */
extern int ConfigVersion;
extern HINSTANCE hInst;
extern HWND hMainWnd;
extern HMENU hMenu;
extern HACCEL hAccelTable;
extern std::set<HWND> hWindows;
extern BOOL MaskKeyboard;
extern BOOL MaskMouse;
extern HWND hDebug;
extern HCURSOR CursorNormal, CursorCross, *CurrentCursor;
extern BOOL CursorOnOutput;
extern BOOL prev_multiCanSave;
extern TCHAR ProgPath[MAX_PATH];
extern TCHAR DataPath[MAX_PATH];
extern TCHAR Path_ROM[MAX_PATH];
extern TCHAR Path_NMV[MAX_PATH];
extern TCHAR Path_AVI[MAX_PATH];
extern TCHAR Path_PAL[MAX_PATH];
void BrowseFolder(const TCHAR *dir);
BOOL ProcessMessages(void);
extern TCHAR TitlebarBuffer[256];
extern int TitlebarDelay;
void UpdateTitlebar(void);
void PrintTitlebar(const TCHAR *Text, ...);
void AddDebug(const TCHAR *txt);
void UpdateInterface(void);
#define writeByte(val) { unsigned char _val = val; fwrite(&_val, 1, 1, out); clen++; }
#define writeWord(val) { unsigned short _val = val; fwrite(&_val, 2, 1, out); clen += 2; }
#define writeLong(val) { unsigned long _val = val; fwrite(&_val, 4, 1, out); clen += 4; }
#define write64(val) { unsigned long long _val = val; fwrite(&_val, 8, 1, out); clen += 8; }
#define writeBool(val) { bool _val = val; fwrite(&_val, sizeof(bool), 1, out); clen += sizeof(bool); }
#define writeArray(val,len) { int _len = len; fwrite(val, 1, _len, out); clen += _len; }
#define readByte(val) { unsigned char _val = 0; (void)!fread(&_val, 1, 1, in); val = _val; clen++; }
#define readWord(val) { unsigned short _val = 0; (void)!fread(&_val, 2, 1, in); val = _val; clen += 2; }
#define readLong(val) { unsigned long _val = 0; (void)!fread(&_val, 4, 1, in); val = _val; clen += 4; }
#define read64(val) { unsigned long long _val = 0; (void)!fread(&_val, 8, 1, in); val = _val; clen += 8; }
#define readBool(val) { bool _val = false; (void)!fread(&_val, sizeof(bool), 1, in); val = _val; clen += sizeof(bool); }
#define readArray(val,len) { int _len = len; (void)!fread(val, 1, _len, in); clen += _len; }
