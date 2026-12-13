#pragma once
#include "stdafx.h"
namespace Controllers {
extern bool capsLock, scrollLock;
struct StdPort {
  virtual ~StdPort() {}
  virtual unsigned char Read(void) = 0;
  virtual void Write(unsigned char) = 0;
  virtual void Frame(unsigned char) {}
  virtual void CPUCycle(void) {}
};
struct ExpPort {
  virtual ~ExpPort() {}
  virtual unsigned char Read1(void) { return 0; }
  virtual unsigned char Read2(void) { return 0; }
  virtual void Write(unsigned char) {}
  virtual void Frame(unsigned char) {}
  virtual void CPUCycle(void) {}
};
extern StdPort *Port1, *Port2, *FSPort1, *FSPort2, *FSPort3, *FSPort4;
extern ExpPort *PortExp;
extern BOOL EnableOpposites;
extern BYTE KeyState[256];
extern DIMOUSESTATE2 MouseState;
void Init(void); void Destroy(void); void Write(unsigned char);
void SetButtons(int port, unsigned char buttons);
}
