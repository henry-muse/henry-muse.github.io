#pragma once
#include "stdafx.h"
#include "MapperInterface.h"
namespace PlugThruDevice {
extern bool button;
extern int buttonCount;
void checkButton(void);
void pressButton(void);
void releaseButton(void);
bool loadBIOS(TCHAR*, uint8_t*, size_t);
}
