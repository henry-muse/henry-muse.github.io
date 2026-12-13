#pragma once
#include "stdafx.h"
namespace Sound {
extern short *buffer;
extern unsigned long LockSize, MHz;
extern int buflen, Cycles;
extern BOOL isEnabled;
void Init(void); void Destroy(void); void Start(void); void Stop(void);
void SoundOFF(void); void SoundON(void); void Run(void); void SetRegion(void);
}
