#pragma once
#include "stdafx.h"
#define PALETTE_NES 0
#define PALETTE_VT01 1024
#define PALETTE_VT03 1536
#define PALETTE_VT32 5632
#define PALETTE_VT32_8BPP 9728
#define PALETTE_VT369 13824
#define PALETTE_END 46592
namespace GFX {
extern bool apertureChanged, smallLCDMode, verticalMode, verticalFlip;
extern int SIZEX, SIZEY, OFFSETX, OFFSETY;
extern uint32_t frameCount;
extern unsigned char RawPalette[8][64][3];
extern unsigned long Palette32[PALETTE_END];
extern BOOL Fullscreen, ScreenshotRequested;
extern int FPSnum, FPSCnt, WantFPS;
extern BOOL SlowDown, RepaintInProgress;
extern int SlowRate;
void Init(void); void Destroy(void); void SetRegion(void); void Start(void); void Stop(void);
void DrawScreen(void); void Update(void); void Repaint(void);
}
