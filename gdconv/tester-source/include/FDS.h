#pragma once
#include "stdafx.h"
#include "MapperInterface.h"
namespace FDS {
extern char gameName[5];
extern bool pendingData;
extern unsigned int diskPosition;
extern uint8_t lastErrorCode;
void sync(void);
void load(bool);
void reset(RESET_TYPE);
int saveLoad(STATE_TYPE,int,unsigned char*);
void cpuCycle(void);
void checkIRQ(void);
int readReg(int,int);
int readRegDebug(int,int);
void writeReg(int,int,int);
void initTrap(void);
void applyPatches(void);
std::vector<uint8_t> diskReadBlock(uint8_t,size_t);
uint8_t getCPUByte(uint16_t);
uint16_t getCPUWord(uint16_t);
void putCPUByte(uint16_t,uint8_t);
void putCPUWord(uint16_t,uint16_t);
void putPPUByte(uint16_t,uint8_t);
}
