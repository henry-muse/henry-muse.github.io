#pragma once
#include "stdafx.h"
namespace Debugger {
extern int which;
extern BOOL Enabled;
extern int Mode;
extern BOOL NTabChanged, PalChanged, PatChanged, SprChanged, Step;
void Init(void); void Destroy(void); void Update(int);
}
