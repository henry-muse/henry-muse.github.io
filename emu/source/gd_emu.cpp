// Stripped private web port: Nintendulator CPU/PPU/APU core + Doctor-only
// device semantics adapted from plugThruDevice_TurboGameDoctor.cpp and the
// consensus mode 6/7 behaviour of the 1M/SMC device code.  The desktop
// loader's DISKSYS.ROM / Doctor BIOS dependency is replaced by an HLE loader:
// Doctor disk sides are parsed directly and loaded into device RAM.
#include "stdafx.h"
#include "Nintendulator.h"
#include "Settings.h"
#include "MapperInterface.h"
#include "NES.h"
#include "CPU.h"
#include "PPU.h"
#include "APU.h"
#include "GFX.h"
#include "Sound.h"
#include "Controllers.h"
#include "Debugger.h"
#include "Cheats.hpp"
#include "FDS.h"
#include "plugThruDevice.hpp"
#include <algorithm>
#include <cstdarg>
#include <string>

// ---------------------------------------------------------------- globals
int ConfigVersion = 1;
HINSTANCE hInst = nullptr;
HWND hMainWnd = nullptr;
HMENU hMenu = nullptr;
HACCEL hAccelTable = nullptr;
std::set<HWND> hWindows;
BOOL MaskKeyboard = FALSE, MaskMouse = FALSE;
HWND hDebug = nullptr;
HCURSOR CursorNormal = nullptr, CursorCross = nullptr, *CurrentCursor = nullptr;
BOOL CursorOnOutput = FALSE, prev_multiCanSave = FALSE;
TCHAR ProgPath[MAX_PATH] = {0}, DataPath[MAX_PATH] = {0};
TCHAR Path_ROM[MAX_PATH] = {0}, Path_NMV[MAX_PATH] = {0};
TCHAR Path_AVI[MAX_PATH] = {0}, Path_PAL[MAX_PATH] = {0};
TCHAR TitlebarBuffer[256] = {0};
int TitlebarDelay = 0;
void BrowseFolder(const TCHAR*) {}
BOOL ProcessMessages(void) { return TRUE; }
void UpdateTitlebar(void) {}
void PrintTitlebar(const TCHAR*, ...) {}
void AddDebug(const TCHAR*) {}
void UpdateInterface(void) {}

namespace Settings {
int	plugThruDevice;
BOOL	AutoCorrect;
BOOL	AutoRun;
BOOL	dbgVisible;
Region	DefaultRegion;
BOOL	GameGenie;
int	SizeMult;
BOOL	FixAspect;
BOOL	FastLoad;
CommitMode CommitMode35 = COMMIT_DISCARD;
BOOL	HardGameSaver;
BOOL	SkipSRAMSave;
BOOL	IgnoreFDSCRC;
BOOL	AutoSave;
BOOL	LogBadOps;
int	RAMInitialization;
BOOL	BootWithDisabledFrameIRQ;
int	ExpansionAudioVolume;
int	LowPassFilterAPU;
BOOL	LowPassFilterOneBus;
BOOL	NonlinearMixing;
BOOL	SoundEnabled;
BOOL	SwapDutyCycles;
BOOL	BootlegExpansionAudio;
BOOL	CleanN163;
BOOL	PreventWaveformClash;
BOOL	RemoveDPCMBuzz;
BOOL	RemoveDPCMPops;
BOOL	ReverseDPCM;
BOOL	DMCJoypadCorruption;
int	Xstart;
int	Xend;
int	Ystart;
int	Yend;
BOOL	DisablePeriodicNoise;
BOOL	VT369SoundHLE;
BOOL	DisableEmphasis;
BOOL	IgnoreRaceCondition;
int	VSDualScreens;
BOOL	VSync;
int	VT03Palette;
BOOL    VT32RemoveBlueishCast = FALSE;
BOOL	PPUSoftReset;
BOOL	PPUNeverClip;
BOOL	Dendy60Hz;
BOOL	DendyNTSCAspect;
BOOL	DendySwapEmphasis;
BOOL	DisableOAMData;
BOOL	NoSpriteLimit;
BOOL	PPUQuirks;
BOOL	upByOne;
BOOL	aFSkip;
int	FSkip;
BOOL	NTSCto709;
int	NTSCHue;
int	NTSCAxis;
int	NTSCSaturation;
int	PALSaturation;
BOOL	PALTweakedAngles;
BOOL	PALTweakedAnglesBlue0B;
BOOL	PALTweakedAnglesTeal0B;
BOOL	PALTweakedAnglesBright0B;
PALETTE Palette[PALREGION_MAX] = {};
int	RGBSaturation;
BOOL	RGBto709;
BOOL	RGBSelectiveDesaturation;
BOOL	Scanlines;
BOOL	NTSCSetup;
BOOL	NTSCKeepSaturation;
TCHAR	CustPalette[PALREGION_MAX][MAX_PATH] = {};
TCHAR	Path_ROM[MAX_PATH] = {};
TCHAR	Path_NMV[MAX_PATH] = {};
TCHAR	Path_AVI[MAX_PATH] = {};
TCHAR	Path_PAL[MAX_PATH] = {};
TCHAR	Path_NST[MAX_PATH] = {};
TCHAR	Path_BMP[MAX_PATH] = {};
TCHAR	Path_CopyNES[MAX_PATH] = {};
PALETTE DefaultPalette[PALREGION_MAX] = {};
} // namespace Settings

// ---------------------------------------------------------------- NES globals
namespace NES {
TCHAR CurrentFilename[MAX_PATH] = {0};
int SRAM_Size = 0;
int PRGSizeROM = 0, PRGSizeRAM = 0, CHRSizeROM = 0, CHRSizeRAM = 0;
int PRGMaskROM = 0, PRGMaskRAM = 0, CHRMaskROM = 0, CHRMaskRAM = 0;
BOOL ROMLoaded = FALSE;
volatile BOOL Running = FALSE;
BOOL Scanline = FALSE;
int WhichScreenToShow = 0;
int WhichRGBPalette = 0;
volatile int DoStop = 0;
BOOL FrameStep = FALSE, GotStep = FALSE, HasMenu = FALSE, GenericMulticart = FALSE;
int NewPC = 0;
Settings::Region CurRegion = Settings::REGION_NTSC;
unsigned char CPU_RAM[8192] = {0};
unsigned char coin1 = 0, coin2 = 0, mic = 0;
uint32_t coinDelay1 = 0, coinDelay2 = 0, micDelay = 0;
char fdsGameID[5] = {0};
std::vector<std::vector<uint8_t>> disk28;
TCHAR name28[MAX_PATH] = {0};
unsigned int side28 = 0;
bool modified28 = false, writeProtected28 = true;
std::mutex busy28;
int fqdFusemap = 0;
int currentPlugThruDevice = 0;
std::vector<uint8_t> disk35;
TCHAR name35[MAX_PATH] = {0};
std::mutex busy35;
DWORD getMask(unsigned int v) { DWORD m = 0; while (m < v) m = (m << 1) | 1; return m; }
void SetRegion(Settings::Region r) {
  CurRegion = r;
  if (PPU::PPU[0]) PPU::PPU[0]->SetRegion();
  if (APU::APU[0]) APU::APU[0]->SetRegion();
}
} // namespace NES

EmulatorInterface EI;
ROMInfo RI;
DLLInfo *DI = nullptr;
MapperInfo *MI = nullptr;
MapperInfo *MI2 = nullptr;

namespace Debugger {
int which = 0; BOOL Enabled = FALSE; int Mode = 0;
BOOL NTabChanged = FALSE, PalChanged = FALSE, PatChanged = FALSE, SprChanged = FALSE, Step = FALSE;
void Init(void) {} void Destroy(void) {} void Update(int) {}
}
namespace Cheats { uint8_t readCPUMemory(unsigned int, uint8_t v) { return v; } }
namespace AVI { bool Recording = false; void Init(void) {} void Destroy(void) {} }
namespace FDS {
char gameName[5] = {0};
bool pendingData = false;
unsigned int diskPosition = 0;
uint8_t lastErrorCode = 0;
void sync(void) {}
void load(bool) {}
void reset(RESET_TYPE) {}
int saveLoad(STATE_TYPE, int offset, unsigned char*) { return offset; }
void cpuCycle(void) {} // Doctor HLE path: no FDS drive/BIOS emulation needed.
void checkIRQ(void) {}
int readReg(int, int) { return 0; }
int readRegDebug(int, int) { return 0; }
void writeReg(int, int, int) {}
void initTrap(void) {}
void applyPatches(void) {}
std::vector<uint8_t> diskReadBlock(uint8_t, size_t) { lastErrorCode = 1; return {}; }
uint8_t getCPUByte(uint16_t a) { return CPU::CPU[0]->MemGetA(a); }
uint16_t getCPUWord(uint16_t a) { return getCPUByte(a) | (getCPUByte(a + 1) << 8); }
void putCPUByte(uint16_t a, uint8_t v) { CPU::CPU[0]->MemSet(a, v); }
void putCPUWord(uint16_t a, uint16_t v) { putCPUByte(a, v & 0xFF); putCPUByte(a + 1, v >> 8); }
void putPPUByte(uint16_t, uint8_t) {}
} // namespace FDS
namespace PlugThruDevice {
bool button = false;
int buttonCount = 0;
void checkButton(void) {}
void pressButton(void) { button = true; }
void releaseButton(void) { button = false; }
bool loadBIOS(TCHAR*, uint8_t*, size_t) { return false; } // deliberately unused
} // namespace PlugThruDevice

// VGMCapture is never instantiated (APU::vgm stays null); link stubs only.
VGMCapture::VGMCapture(FILE*) {}
VGMCapture::~VGMCapture() {}
void VGMCapture::nextTick() {}
void VGMCapture::ioWrite_APU1(uint8_t, uint8_t) {}
void VGMCapture::ioWrite_APU2(uint8_t, uint8_t) {}
void VGMCapture::ioWrite_FDS(uint8_t, uint8_t) {}
void VGMCapture::ioWrite_MMC5(uint8_t, uint8_t) {}
void VGMCapture::ioWrite_N163(uint8_t, uint8_t) {}
void VGMCapture::ioWrite_VRC6(uint16_t, uint8_t) {}
void VGMCapture::ioWrite_VRC7(uint8_t, uint8_t) {}
void VGMCapture::ioWrite_YM2149(uint8_t, uint8_t) {}
void VGMCapture::ioWrite_YM2413(uint8_t, uint8_t) {}
void VGMCapture::logTimeDifference(void) {}

// ---------------------------------------------------------------- controllers
namespace Controllers {
bool capsLock = false, scrollLock = false;
BOOL EnableOpposites = TRUE;
BYTE KeyState[256] = {0};
DIMOUSESTATE2 MouseState = {};
struct Pad : StdPort {
  uint8_t buttons = 0, shift = 0;
  bool strobe = false;
  unsigned char Read(void) override {
    unsigned char r = (shift & 1) | 0x40;
    shift = (shift >> 1) | 0x80;
    if (strobe) shift = buttons;
    return r;
  }
  void Write(unsigned char v) override {
    strobe = v & 1;
    if (strobe) shift = buttons;
  }
};
struct NullExp : ExpPort {};
static Pad pad1, pad2, fs1, fs2, fs3, fs4;
static NullExp nullExp;
StdPort *Port1 = &pad1, *Port2 = &pad2;
StdPort *FSPort1 = &fs1, *FSPort2 = &fs2, *FSPort3 = &fs3, *FSPort4 = &fs4;
ExpPort *PortExp = &nullExp;
void Init(void) {}
void Destroy(void) {}
void Write(unsigned char v) { pad1.Write(v); pad2.Write(v); }
void SetButtons(int port, unsigned char buttons) {
  if (port == 0) pad1.buttons = buttons;
  else if (port == 1) pad2.buttons = buttons;
}
} // namespace Controllers

// ---------------------------------------------------------------- gfx / sound
namespace GFX {
bool apertureChanged = false, smallLCDMode = false, verticalMode = false, verticalFlip = false;
int SIZEX = 256, SIZEY = 240, OFFSETX = 16, OFFSETY = 0;
uint32_t frameCount = 0;
unsigned char RawPalette[8][64][3] = {};
unsigned long Palette32[PALETTE_END] = {};
BOOL Fullscreen = FALSE, ScreenshotRequested = FALSE;
int FPSnum = 0, FPSCnt = 0, WantFPS = 60;
BOOL SlowDown = FALSE, RepaintInProgress = FALSE;
int SlowRate = 0;
void Init(void) {} void Destroy(void) {} void SetRegion(void) {}
void Start(void) {} void Stop(void) {}
void DrawScreen(void) { frameCount++; }
void Update(void) {} void Repaint(void) {}
} // namespace GFX

namespace Sound {
short *buffer = nullptr;
unsigned long LockSize = 0, MHz = 1789773;
int buflen = 0, Cycles = 0;
BOOL isEnabled = TRUE;
static std::vector<float> samples;
static double phase = 0;
void Init(void) { samples.reserve(8192); }
void Destroy(void) {}
void Start(void) { isEnabled = TRUE; }
void Stop(void) {}
void SoundOFF(void) { isEnabled = FALSE; }
void SoundON(void) { isEnabled = TRUE; }
void SetRegion(void) {}
void Run(void) {
  if (!isEnabled || !APU::APU[0]) return;
  phase += 48000.0;
  if (phase >= 1789773.0) {
    phase -= 1789773.0;
    float v = (float)APU::APU[0]->Output;
    if (v > 1.0f) v = 1.0f;
    if (v < -1.0f) v = -1.0f;
    if (samples.size() < 16384) samples.push_back(v);
  }
}
const float* data() { return samples.data(); }
int length() { return (int)samples.size(); }
void clear() { samples.clear(); }
} // namespace Sound


// ---------------------------------------------------------------- FDS drive (for real BIOS)
// Register semantics per Brad Taylor's FDS technical reference:
//  $4025.0 active(0) stops motor; .1 active(0) motor on (must stay active
//  during transfer or $4032.1 stays 1); .2 1=read 0=write; .3 mirroring;
//  .4 CRC process/output; .6 set while head is in a GAP: resets CRC and
//  waits for the $80 block start mark before delivering bytes; .7 IRQ enable.
//  $4030.0 timer IRQ, .1 byte transfer flag, .3 mirroring, .4 CRC error
//  (set when CRC accumulator != 0), .6 end of head, .7 data available.
//  $4032.0 0=disk inserted, .1 0=head at outer track / ready, .2 0=writable.
namespace FDSDrive {
static std::vector<uint8_t> stream;
static bool inserted=false, enableRegs=false, horiz=false;
static uint16_t timerLatch=0,timerCounter=0;
static bool timerEnabled=false,timerRepeat=false,pendingTimer=false,pendingData=false;
static bool ready=false,motorOnCmd=false,motorRunning=false,readMode=true,endTrack=true;
static unsigned diskPos=0,rewind=0,dataCounter=0;
static bool dataIRQ=false,dataAvail=false,transferFlag=false,crcProcess=false,gapScan=false,markFound=false,endOfHead=false;
static uint8_t dataLatch=0; static int crc=0;
static void crcAdd(uint8_t d){crc|=d<<16;for(int i=0;i<8;i++){if(crc&1)crc^=0x10810;crc>>=1;}}
static void checkIRQ(){ if(CPU::CPU[0]){ if(pendingTimer||pendingData)CPU::CPU[0]->WantIRQ|=IRQ_EXTERNAL; else CPU::CPU[0]->WantIRQ&=~IRQ_EXTERNAL; } }
static int readReg(int a){
  int r=0;
  if(a==0x4030){ r=(pendingTimer?1:0)|(transferFlag?2:0)|(horiz?8:0)|((crc&0xFFFF)?0x10:0)|(endOfHead?0x40:0)|(dataAvail?0x80:0); pendingTimer=false; transferFlag=false; pendingData=false; }
  else if(a==0x4031){ r=dataLatch; dataAvail=false; transferFlag=false; pendingData=false; }
  else if(a==0x4032){ r=(!inserted?0x05:0)|((!ready||!motorOnCmd)?0x02:0)|0x40; }
  else if(a==0x4033){ r=0x80; }
  checkIRQ(); return r;
}
static void writeReg(int a,int v){
  if(a==0x4020)timerLatch=(timerLatch&0xFF00)|(v&0xFF);
  else if(a==0x4021)timerLatch=(timerLatch&0x00FF)|(v<<8);
  else if(a==0x4022){ if(enableRegs){timerRepeat=v&1;timerEnabled=v&2;if(timerEnabled)timerCounter=timerLatch;else pendingTimer=false;} }
  else if(a==0x4023){ enableRegs=v&1; if(!enableRegs)pendingTimer=false; }
  else if(a==0x4024){ pendingData=false; transferFlag=false; if(enableRegs)dataLatch=v; }
  else if(a==0x4025){ if(enableRegs){
    bool prevGap=gapScan, prevCrc=crcProcess;
    bool motorStop=!(v&1);
    motorOnCmd=!(v&2)&&!motorStop;
    readMode=v&4; horiz=v&8; crcProcess=v&0x10; gapScan=v&0x40; dataIRQ=v&0x80;
    if(gapScan&&!prevGap){ markFound=false; crc=0; }
    // FCEU-documented quirk: clearing bit6 (bit4 clear) backs the head up
    // two bytes, so the CRC bytes are re-scanned as part of the next gap.
    if(!gapScan&&prevGap&&!crcProcess) diskPos=diskPos>=2?diskPos-2:0;
    if(!prevCrc&&crcProcess&&!readMode){ crcAdd(0); crcAdd(0); }
    if(motorStop){
      motorRunning=false; ready=false; endTrack=true; endOfHead=false;
      rewind=1200; diskPos=0; markFound=false;
      dataAvail=false; transferFlag=false; pendingData=false;
    } else if(motorOnCmd&&!motorRunning){
      motorRunning=true;
      if(endTrack&&rewind==0)rewind=1200;
    }
    // bit1 deactivated (motorOnCmd false, bit0=1): motor keeps running
    // until the head reaches the inner track, per the reference.
  } }
  checkIRQ();
}
static void cycle(){
  if(enableRegs&&timerEnabled){ if(timerCounter==0){pendingTimer=true; if(timerRepeat)timerCounter=timerLatch; else timerEnabled=false;} else timerCounter--; }
  if(!motorRunning){ checkIRQ(); return; }
  // One byte every ~149 CPU cycles (typical FDS transfer rate).
  if(++dataCounter<149){ checkIRQ(); return; }
  dataCounter=0;
  if(endTrack){
    // Head rewinding to the outer track; position does not advance.
    if(rewind>0)rewind--;
    if(rewind==0){ endTrack=false; ready=true; diskPos=0; }
    checkIRQ(); return;
  }
  if(!inserted){ checkIRQ(); return; }
  uint8_t byte=diskPos<stream.size()?stream[diskPos]:0;
  if(readMode){
    if(gapScan&&!markFound){
      if(byte==0x80){ markFound=true; crc=0; crcAdd(0x80); }
    } else {
      dataLatch=byte; crcAdd(byte);
      dataAvail=true; transferFlag=true; if(dataIRQ)pendingData=true;
    }
  } else {
    uint8_t out=0;
    if(gapScan){
      if(!markFound){ markFound=true; crc=0; }
      if(crcProcess){ out=crc&0xFF; crc>>=8; }
      else { out=dataLatch; crcAdd(out); }
    }
    if(diskPos<stream.size())stream[diskPos]=out;
    dataAvail=true; transferFlag=true; if(dataIRQ)pendingData=true;
  }
  diskPos++;
  if(diskPos>=75500||diskPos>=stream.size()){
    endTrack=true; endOfHead=true; ready=false; motorRunning=false; rewind=1200;
  }
  checkIRQ();
}
static void insert(std::vector<uint8_t> st){stream=std::move(st);inserted=true;diskPos=0;endTrack=true;endOfHead=false;ready=false;motorRunning=false;rewind=1200;markFound=false;dataAvail=false;transferFlag=false;pendingData=false;}
static void rewindToStart(){if(inserted){diskPos=0;endTrack=true;endOfHead=false;ready=false;motorRunning=false;rewind=1200;markFound=false;dataAvail=false;transferFlag=false;pendingData=false;}}
static void eject(){inserted=false;stream.clear();motorRunning=false;ready=false;endTrack=true;endOfHead=false;diskPos=0;dataAvail=false;transferFlag=false;pendingData=false;}
} // namespace FDSDrive

// ---------------------------------------------------------------- Doctor device
namespace Doctor {
static uint8_t prgram[512 * 1024];
static uint8_t chrram[256 * 1024];
static uint8_t wram[32 * 1024];
static uint8_t scratch[2];
static uint8_t cache[64];
static uint8_t modeGD = 4, latchGD = 0, chrGD = 0, mirroring = 2;
static bool protectPRG = true, lockCHR = false;
static uint8_t prgGD[4] = {12, 13, 14, 15};
static uint8_t prgMC[4] = {12, 13, 14, 15};
static uint8_t chrTGD[8] = {0,1,2,3,4,5,6,7};
static bool prgModeMC = false, prgModeTGD = false, chrModeTGD = false;
static uint8_t prgLoad = 0, val43FF = 0, bankWRAM = 3;
static bool mapARAM = false;
static uint16_t tgdCounter = 0, tgdTarget = 0;
static uint8_t lastCHRBank = 0;
static bool loaded = false;
static uint8_t bios[8192] = {0};
static bool haveBIOS = false;
static bool biosIsFDS = false;      // supplied BIOS is a plain FDS BIOS
static bool takeoverPending = false;
static bool awaitingSide = false;
static int insertedFinal = 0;
static bool insertedDoctor = false;
static std::vector<uint8_t> insertedSide;
static std::vector<std::vector<uint8_t>> takeoverSides;
static bool gameMode = true;
static std::string status = "未載入";
static std::string error;

static void sync();
static int traceLeft = -1;
static void traceWrite(const char* what, int addr, int val) {
  if (traceLeft < 0) traceLeft = getenv("GD_TRACE") ? atoi(getenv("GD_TRACE")) : 0;
  if (traceLeft > 0) {
    traceLeft--;
    fprintf(stderr, "TRACE %s %04X=%02X pc=%04X mode=%d prgMC=%d,%d,%d,%d chrTGD=%d,%d,%d,%d,%d,%d,%d,%d chrMode=%d prgTGD=%d mirror=%d\n",
            what, addr, val, CPU::CPU[0] ? CPU::CPU[0]->PC : 0, modeGD,
            prgMC[0], prgMC[1], prgMC[2], prgMC[3],
            chrTGD[0], chrTGD[1], chrTGD[2], chrTGD[3], chrTGD[4], chrTGD[5], chrTGD[6], chrTGD[7],
            chrModeTGD, prgModeTGD, mirroring);
  }
}
static int cpuRead_gd(int bank, int addr) {
  int index = (bank & 7) >> 1;
  return prgram[((prgGD[index] & 0x3F) << 13) | ((bank & 1) << 12) | addr];
}
static void cpuWrite_gd(int bank, int addr, int val) {
  traceWrite("latch", 0x8000 | (bank << 12) | addr, val);
  if (protectPRG) {
    latchGD = (uint8_t)val;
    prgMC[(bank & 7) >> 1] = (uint8_t)(val >> 2);
    sync();
  } else {
    int index = (bank & 7) >> 1;
    prgram[((prgGD[index] & 0x3F) << 13) | ((bank & 1) << 12) | addr] = (uint8_t)val;
  }
}
static int cpuRead_mc(int bank, int addr) {
  int index = (bank & 7) >> 1;
  int prgBank = prgMC[index] & 0x0F;
  if (~bank & 4) prgBank |= (val43FF >> 2) & 0x10;
  if (prgModeTGD) prgBank = prgMC[index] & 0x3F;
  return prgram[((prgBank & 0x3F) << 13) | ((bank & 1) << 12) | addr];
}
static void cpuWrite_mc(int bank, int addr, int val) {
  if (protectPRG) cpuWrite_gd(bank, addr, val);
  else {
    int index = (bank & 7) >> 1;
    int prgBank = prgMC[index] & 0x0F;
    if (~bank & 4) prgBank |= (val43FF >> 2) & 0x10;
    if (prgModeTGD) prgBank = prgMC[index] & 0x3F;
    prgram[((prgBank & 0x3F) << 13) | ((bank & 1) << 12) | addr] = (uint8_t)val;
  }
}
static int cpuRead_wram(int bank, int addr) {
  int b = mapARAM ? (bankWRAM & 3) : 0;
  return wram[(b << 13) | ((bank & 1) << 12) | addr];
}
static void cpuWrite_wram(int bank, int addr, int val) {
  int b = mapARAM ? (bankWRAM & 3) : 0;
  wram[(b << 13) | ((bank & 1) << 12) | addr] = (uint8_t)val;
}
static int cpuRead_open(int, int) { return CPU::CPU[0]->LastRead; }
static void cpuWrite_open(int, int, int) {}
static int cpuRead_bios(int bank, int addr) { return bios[((bank & 1) << 12) | addr]; }
static int cpuRead_load(int bank, int addr) {
  return prgram[((prgLoad & 0xF) << 15) | ((bank & 7) << 12) | addr];
}
static void cpuWrite_load(int bank, int addr, int val) {
  prgram[((prgLoad & 0xF) << 15) | ((bank & 7) << 12) | addr] = (uint8_t)val;
}
static int ppuRead_bios(int, int addr) { return bios[0x1000 | (addr & 0xFFF)]; }

static int ppuRead_chr(int bank, int addr) {
  if (chrModeTGD) return chrram[((chrTGD[bank] & 0xFF) << 10) | addr];
  int chrOR = (chrTGD[bank] & 0xE0) >> 3;
  return chrram[(((chrGD | chrOR) & 0x1F) << 13) | (bank << 10) | addr];
}
static void ppuWrite_chr(int bank, int addr, int val) {
  if (modeGD >= 5 && !(mirroring & 2)) lockCHR = !!(mirroring & 1);
  bool writable = (modeGD < 4 && !lockCHR) ||
                  (modeGD == 4 && !lockCHR && !(mirroring & 2)) ||
                  !protectPRG || !gameMode;
  if (!writable) return;
  if (chrModeTGD) chrram[((chrTGD[bank] & 0xFF) << 10) | addr] = (uint8_t)val;
  else {
    int chrOR = (chrTGD[bank] & 0xE0) >> 3;
    chrram[(((chrGD | chrOR) & 0x1F) << 13) | (bank << 10) | addr] = (uint8_t)val;
  }
}
static int readNT_V(int bank, int addr) { return PPU::PPU[0]->VRAM[bank & 1][addr & 0x3FF]; }
static int readNT_H(int bank, int addr) { return PPU::PPU[0]->VRAM[(bank >> 1) & 1][addr & 0x3FF]; }
static int readNT_0(int, int addr) { return PPU::PPU[0]->VRAM[0][addr & 0x3FF]; }
static int readNT_1(int, int addr) { return PPU::PPU[0]->VRAM[1][addr & 0x3FF]; }
static void writeNT_V(int bank, int addr, int val) {
  if (bank == 0xF && addr >= 0xF00) cache[(addr & 0x1F) | 0x20] = (uint8_t)val;
  else PPU::PPU[0]->VRAM[bank & 1][addr & 0x3FF] = (uint8_t)val;
}
static void writeNT_H(int bank, int addr, int val) {
  if (bank == 0xF && addr >= 0xF00) cache[(addr & 0x1F) | 0x20] = (uint8_t)val;
  else PPU::PPU[0]->VRAM[(bank >> 1) & 1][addr & 0x3FF] = (uint8_t)val;
}
static void writeNT_0(int bank, int addr, int val) {
  if (bank == 0xF && addr >= 0xF00) cache[(addr & 0x1F) | 0x20] = (uint8_t)val;
  else PPU::PPU[0]->VRAM[0][addr & 0x3FF] = (uint8_t)val;
}
static void writeNT_1(int bank, int addr, int val) {
  if (bank == 0xF && addr >= 0xF00) cache[(addr & 0x1F) | 0x20] = (uint8_t)val;
  else PPU::PPU[0]->VRAM[1][addr & 0x3FF] = (uint8_t)val;
}

static void sync() {
  if (haveBIOS && !gameMode) {
    if (!CPU::CPU[0] || !PPU::PPU[0]) return;
    for (int bank = 0x6; bank <= 0xD; bank++) {
      CPU::CPU[0]->ReadHandler[bank] = mapARAM ? cpuRead_wram : cpuRead_load;
      CPU::CPU[0]->ReadHandlerDebug[bank] = CPU::CPU[0]->ReadHandler[bank];
      CPU::CPU[0]->WriteHandler[bank] = mapARAM ? cpuWrite_wram : cpuWrite_load;
      CPU::CPU[0]->PRGPointer[bank] = mapARAM ? &wram[(bank & 1) << 12]
        : &prgram[((prgLoad & 0xF) << 15) | ((bank & 7) << 12)];
    }
    for (int bank = 0xE; bank <= 0xF; bank++) {
      CPU::CPU[0]->ReadHandler[bank] = cpuRead_bios;
      CPU::CPU[0]->ReadHandlerDebug[bank] = cpuRead_bios;
      CPU::CPU[0]->WriteHandler[bank] = cpuWrite_open;
      CPU::CPU[0]->PRGPointer[bank] = &bios[(bank & 1) << 12];
    }
    for (int bank = 0; bank < 8; bank++) {
      PPU::PPU[0]->ReadHandler[bank] = chrModeTGD ? ppuRead_bios : ppuRead_chr;
      PPU::PPU[0]->ReadHandlerDebug[bank] = PPU::PPU[0]->ReadHandler[bank];
      PPU::PPU[0]->WriteHandler[bank] = ppuWrite_chr;
      PPU::PPU[0]->CHRPointer[bank] = chrModeTGD ? &bios[0x1000 + (bank & 3) * 0x400]
        : &chrram[(((chrGD | ((chrTGD[bank] & 0xE0) >> 3)) & 0x1F) << 13) | (bank << 10)];
      PPU::PPU[0]->Writable[bank] = TRUE;
    }
    FPPURead readNT = readNT_V; FPPUWrite writeNT = writeNT_V;
    switch (mirroring) {
      case 0: readNT = readNT_0; writeNT = writeNT_0; break;
      case 1: readNT = readNT_1; writeNT = writeNT_1; break;
      case 2: readNT = readNT_V; writeNT = writeNT_V; break;
      case 3: readNT = readNT_H; writeNT = writeNT_H; break;
    }
    for (int bank = 0x8; bank <= 0xF; bank++) {
      PPU::PPU[0]->ReadHandler[bank] = readNT;
      PPU::PPU[0]->ReadHandlerDebug[bank] = readNT;
      PPU::PPU[0]->WriteHandler[bank] = writeNT;
      int nt = mirroring == 1 ? 1 : mirroring == 2 ? (bank & 1) : mirroring == 3 ? ((bank >> 1) & 1) : 0;
      PPU::PPU[0]->CHRPointer[bank] = PPU::PPU[0]->VRAM[nt];
      PPU::PPU[0]->Writable[bank] = TRUE;
    }
    return;
  }
  switch (modeGD) {
    case 0:
      prgGD[0] = ((latchGD & 7) << 1) | 0; prgGD[1] = ((latchGD & 7) << 1) | 1;
      prgGD[2] = 14; prgGD[3] = 15; chrGD = 0; break;
    case 1:
      prgGD[0] = ((latchGD & ~3) >> 1) | 0; prgGD[1] = ((latchGD & ~3) >> 1) | 1;
      prgGD[2] = 14; prgGD[3] = 15; chrGD = latchGD & 3; break;
    case 2:
      prgGD[0] = ((latchGD & 15) << 1) | 0; prgGD[1] = ((latchGD & 15) << 1) | 1;
      prgGD[2] = 30; prgGD[3] = 31; chrGD = 0; break;
    case 3:
      prgGD[0] = 30; prgGD[1] = 31;
      prgGD[2] = ((latchGD & 15) << 1) | 0; prgGD[3] = ((latchGD & 15) << 1) | 1;
      chrGD = (latchGD >> 4) & 3; break;
    case 4:
      prgGD[0] = ((latchGD & 0x30) >> 2) | 0; prgGD[1] = ((latchGD & 0x30) >> 2) | 1;
      prgGD[2] = ((latchGD & 0x30) >> 2) | 2; prgGD[3] = ((latchGD & 0x30) >> 2) | 3;
      chrGD = latchGD & 3; break;
    case 5:
      prgGD[0] = 12; prgGD[1] = 13; prgGD[2] = 14; prgGD[3] = 15;
      chrGD = latchGD & 3; break;
    case 6: // consensus CNROM-128 semantics (see PORT-NOTES)
      prgGD[0] = 12; prgGD[1] = 13; prgGD[2] = 14; prgGD[3] = 15;
      chrGD = latchGD & 1; break;
    case 7: // consensus NROM semantics
      prgGD[0] = 12; prgGD[1] = 13; prgGD[2] = 14; prgGD[3] = 15;
      chrGD = 0; break;
  }
  if (prgModeMC) chrGD = latchGD & 3;
  if (!CPU::CPU[0] || !PPU::PPU[0]) return;
  for (int bank = 0x8; bank <= 0xF; bank++) {
    CPU::CPU[0]->ReadHandler[bank] = (prgModeMC || prgModeTGD) ? cpuRead_mc : cpuRead_gd;
    CPU::CPU[0]->ReadHandlerDebug[bank] = CPU::CPU[0]->ReadHandler[bank];
    CPU::CPU[0]->WriteHandler[bank] = (prgModeMC || prgModeTGD) ? cpuWrite_mc : cpuWrite_gd;
  }
  for (int bank = 0; bank < 8; bank++) {
    PPU::PPU[0]->ReadHandler[bank] = ppuRead_chr;
    PPU::PPU[0]->ReadHandlerDebug[bank] = ppuRead_chr;
    PPU::PPU[0]->WriteHandler[bank] = ppuWrite_chr;
  }
  FPPURead readNT = readNT_V; FPPUWrite writeNT = writeNT_V;
  switch (mirroring) {
    case 0: readNT = readNT_0; writeNT = writeNT_0; break;
    case 1: readNT = readNT_1; writeNT = writeNT_1; break;
    case 2: readNT = readNT_V; writeNT = writeNT_V; break;
    case 3: readNT = readNT_H; writeNT = writeNT_H; break;
  }
  for (int bank = 0x8; bank <= 0xF; bank++) {
    PPU::PPU[0]->ReadHandler[bank] = readNT;
    PPU::PPU[0]->ReadHandlerDebug[bank] = readNT;
    PPU::PPU[0]->WriteHandler[bank] = writeNT;
  }
  // PPU sprite-overflow fetch reads CHRPointer directly, bypassing handlers.
  for (int bank = 0; bank < 8; bank++) {
    if (chrModeTGD) PPU::PPU[0]->CHRPointer[bank] = &chrram[(chrTGD[bank] & 0xFF) << 10];
    else {
      int chrOR = (chrTGD[bank] & 0xE0) >> 3;
      PPU::PPU[0]->CHRPointer[bank] =
          &chrram[(((chrGD | chrOR) & 0x1F) << 13) | (bank << 10)];
    }
    PPU::PPU[0]->Writable[bank] = TRUE;
  }
  for (int bank = 0x8; bank <= 0xF; bank++) {
    int nt = 0;
    if (mirroring == 1) nt = 1;
    else if (mirroring == 2) nt = bank & 1;
    else if (mirroring == 3) nt = (bank >> 1) & 1;
    PPU::PPU[0]->CHRPointer[bank] = PPU::PPU[0]->VRAM[nt];
    PPU::PPU[0]->Writable[bank] = TRUE;
  }
  for (int i = 0; i < 4; i++) {
    int b = prgModeMC || prgModeTGD ? (prgMC[i] & 0x3F) : (prgGD[i] & 0x3F);
    CPU::CPU[0]->PRGPointer[8 + i * 2] = &prgram[b << 13];
    CPU::CPU[0]->PRGPointer[9 + i * 2] = &prgram[(b << 13) | 0x1000];
  }
}

static int cpuRead_reg(int bank, int addr) {
  int a = 0x4000 | addr;
  if (a < 0x4018) return APU::IntRead(bank, addr);
  if (a >= 0x4020 && a <= 0x4033) return FDSDrive::readReg(a);
  if (a >= 0x4800) return haveBIOS ? bios[a & 0x7FF] : CPU::CPU[0]->LastRead;
  if (a >= 0x45C0 && a <= 0x45FF) return cache[a - 0x45C0];
  switch (a) {
    case 0x4400: case 0x4401: case 0x4402: case 0x4403:
    case 0x4404: case 0x4405: case 0x4406: case 0x4407:
      return chrTGD[a & 7];
    case 0x4408: case 0x4409: case 0x440A: case 0x440B:
      return (prgMC[a & 3] << 2) | (latchGD & 3);
    case 0x440C: return tgdCounter >> 8;
    case 0x440D: return tgdCounter & 0xFF;
    case 0x4410: return (gameMode ? 0x01 : 0x00) | 0x02;
    case 0x4411:
      return bankWRAM | (mapARAM ? 0x04 : 0) | ((prgLoad & 8) ? 0x20 : 0) |
             (chrModeTGD ? 0x40 : 0) | (prgModeTGD ? 0x80 : 0);
    case 0x4412: case 0x4413: return scratch[a & 1];
    case 0x4414: return val43FF & 0xF3;
    case 0x4415:
      return (modeGD << 5) | ((mirroring & 1) << 4) | (protectPRG ? 2 : 0) |
             ((mirroring & 2) ? 1 : 0);
    case 0x4416: return prgModeMC ? 0x00 : 0x01;
    case 0x4418: return 0xCD;
    case 0x4419: return 0xEF;
    case 0x4420: return chrTGD[lastCHRBank];
    default: return CPU::CPU[0]->LastRead;
  }
}
static void cpuWrite_reg(int bank, int addr, int val) {
  int a = 0x4000 | addr;
  if (a < 0x4018) { APU::IntWrite(bank, addr, val); return; }
  if (a >= 0x4020 && a <= 0x4025) {
    FDSDrive::writeReg(a, val);
    // $4025.3 selects nametable mirroring (1=horizontal, 0=vertical).
    // This must take effect in BIOS mode: the BIOS keeps its approval
    // string in the $2800 nametable while drawing the logo in $2000, so
    // single-screen mirroring overwrites it and boot fails with ERR.20.
    if (a == 0x4025 && haveBIOS && !gameMode) {
      uint8_t m = (val & 8) ? 3 : 2;
      if (m != mirroring) { mirroring = m; sync(); }
    }
    return;
  }
  traceWrite("reg", a, val);
  if (a >= 0x45C0 && a <= 0x45FF) { cache[a - 0x45C0] = (uint8_t)val; return; }
  switch (a) {
    case 0x4100:
      tgdCounter = (tgdCounter & 0xFF00) | (val & 0xFF);
      if (CPU::CPU[0]) CPU::CPU[0]->WantIRQ &= ~IRQ_EXTERNAL;
      break;
    case 0x4101:
      tgdCounter = (tgdCounter & 0x00FF) | (val << 8);
      if (CPU::CPU[0]) CPU::CPU[0]->WantIRQ &= ~IRQ_EXTERNAL;
      break;
    case 0x42FC: case 0x42FD: case 0x42FE: case 0x42FF:
      gameMode = true;
      modeGD = (uint8_t)(val >> 5);
      protectPRG = !!(a & 2);
      mirroring = (uint8_t)(((a & 1) ? 2 : 0) | ((val & 0x10) ? 1 : 0));
      if (modeGD >= 4) lockCHR = false;
      sync();
      break;
    case 0x43FE: case 0x43FF:
      prgModeMC = !(a & 1);
      chrGD = val & 3;
      latchGD = (uint8_t)val;
      prgLoad = (uint8_t)(((val & 0x30) >> 4) | ((val & 0x08) >> 1) | (prgLoad & 0x08));
      val43FF = (uint8_t)val;
      sync();
      break;
    case 0x4400: case 0x4401: case 0x4402: case 0x4403:
    case 0x4404: case 0x4405: case 0x4406: case 0x4407:
      chrTGD[a & 7] = (uint8_t)val; sync(); break;
    case 0x4408: case 0x4409: case 0x440A: case 0x440B:
      prgMC[a & 3] = (uint8_t)(val >> 2); sync(); break;
    case 0x440C:
      if (CPU::CPU[0]) CPU::CPU[0]->WantIRQ &= ~IRQ_EXTERNAL;
      if (!(val & 0x80)) tgdCounter = 0x8000;
      tgdTarget = (tgdTarget & 0x00FF) | (val << 8);
      break;
    case 0x440D:
      if (CPU::CPU[0]) CPU::CPU[0]->WantIRQ &= ~IRQ_EXTERNAL;
      tgdTarget = (tgdTarget & 0xFF00) | (val & 0xFF);
      break;
    case 0x4411:
      bankWRAM = val & 3;
      mapARAM = !!(val & 0x04);
      prgLoad = (uint8_t)((prgLoad & ~0x08) | ((val & 0x20) ? 0x08 : 0));
      chrModeTGD = !!(val & 0x40);
      prgModeTGD = !!(val & 0x80);
      sync();
      break;
    case 0x4410: gameMode = !!(val & 1); sync(); break;
    case 0x4412: case 0x4413:
      scratch[a & 1] = (uint8_t)val; break;
    case 0x4FFF:
      // A Doctor disk's first file is the 8-byte header loaded to $4FFF.
      // On real hardware that write wakes the Doctor device, whose own
      // BIOS takes over loading.  If the supplied BIOS is a plain FDS
      // BIOS (no Doctor code), it would load every file to $4FFF+ and
      // then fail the licence-screen check with ERR.20, so emulate the
      // device takeover instead: hand the inserted side(s) to the HLE
      // loader.  A real Doctor BIOS runs natively, untouched.
      if (haveBIOS && !gameMode && biosIsFDS && insertedDoctor && !awaitingSide)
        takeoverPending = true;
      break;
    default: break;
  }
}
static void cpuCycle() {
  FDSDrive::cycle();
  if (tgdTarget & 0x8000) {
    if (tgdCounter == tgdTarget && tgdCounter != 0xFFFF) {
      if (CPU::CPU[0]) CPU::CPU[0]->WantIRQ |= IRQ_EXTERNAL;
    } else tgdCounter++;
  }
}
static void ppuCycle(int addr, int, int, int) {
  if (addr < 0x2000) lastCHRBank = (uint8_t)(addr >> 10);
}
static MapperInfo mapperInfo = {
  nullptr, (TCHAR*)"Doctor", COMPAT_FULL,
  nullptr, nullptr, nullptr, cpuCycle, ppuCycle, nullptr, nullptr, nullptr
};
} // namespace Doctor

// ---------------------------------------------------------------- EI / machine
namespace Sound { const float* data(); int length(); void clear(); }
static uint8_t dummyPage[4096] = {0};
static bool machineReady = false;
static uint8_t rgba[256 * 240 * 4];
static std::vector<std::vector<uint8_t>> pendingSides;

static void eiSetCPURead(int bank, FCPURead fn) {
  CPU::CPU[0]->ReadHandler[bank & 0xF] = fn;
  CPU::CPU[0]->ReadHandlerDebug[bank & 0xF] = fn;
}
static FCPURead eiGetCPURead(int bank) { return CPU::CPU[0]->ReadHandler[bank & 0xF]; }
static void eiSetCPUReadDebug(int bank, FCPURead fn) { CPU::CPU[0]->ReadHandlerDebug[bank & 0xF] = fn; }
static FCPURead eiGetCPUReadDebug(int bank) { return CPU::CPU[0]->ReadHandlerDebug[bank & 0xF]; }
static void eiSetCPUWrite(int bank, FCPUWrite fn) { CPU::CPU[0]->WriteHandler[bank & 0xF] = fn; }
static FCPUWrite eiGetCPUWrite(int bank) { return CPU::CPU[0]->WriteHandler[bank & 0xF]; }
static void eiSetPPURead(int bank, FPPURead fn) {
  PPU::PPU[0]->ReadHandler[bank & 0xF] = fn;
  PPU::PPU[0]->ReadHandlerDebug[bank & 0xF] = fn;
}
static FPPURead eiGetPPURead(int bank) { return PPU::PPU[0]->ReadHandler[bank & 0xF]; }
static void eiSetPPUReadDebug(int bank, FPPURead fn) { PPU::PPU[0]->ReadHandlerDebug[bank & 0xF] = fn; }
static FPPURead eiGetPPUReadDebug(int bank) { return PPU::PPU[0]->ReadHandlerDebug[bank & 0xF]; }
static void eiSetPPUWrite(int bank, FPPUWrite fn) { PPU::PPU[0]->WriteHandler[bank & 0xF] = fn; }
static FPPUWrite eiGetPPUWrite(int bank) { return PPU::PPU[0]->WriteHandler[bank & 0xF]; }
static void eiNoopInt(int) {}
static void eiNoopIntInt(int, int) {}
static int eiGetNeg(int) { return -1; }
static unsigned char* eiGetPtr(int) { return dummyPage; }
static void eiSetPtr(int, unsigned char*, BOOL) {}
static void eiMirror(int m) { Doctor::mirroring = (uint8_t)m; Doctor::sync(); }
static void eiMirrorH() { eiMirror(3); }
static void eiMirrorV() { eiMirror(2); }
static void eiMirror4() { eiMirror(2); }
static void eiMirrorS0() { eiMirror(0); }
static void eiMirrorS1() { eiMirror(1); }
static void eiMirrorCustom(int, int, int, int) { eiMirror(2); }
static void eiSetIRQ(int v) {
  if (v) CPU::CPU[0]->WantIRQ |= IRQ_EXTERNAL;
  else CPU::CPU[0]->WantIRQ &= ~IRQ_EXTERNAL;
}
static void eiSetIRQ2(int, int v) { eiSetIRQ(v); }
static void eiDbgOut(const TCHAR*, ...) {}
static void eiSetPC(int pc) { CPU::CPU[0]->PC = (uint16_t)pc; }
static void eiForceReset(RESET_TYPE) {}
static void eiRegisterWindow(HWND) {}
static void eiStopCPU() {}
static void eiTapeOut(bool) {}
static bool eiTapeIn() { return false; }

static void installHandlers();
static void initMachine() {
  if (machineReady) return;
  Settings::DefaultRegion = Settings::REGION_NTSC;
  Settings::FastLoad = TRUE;
  Settings::IgnoreFDSCRC = TRUE;
  Settings::NonlinearMixing = TRUE;
  Settings::SoundEnabled = TRUE;
  Settings::PPUQuirks = TRUE;
  Settings::Xend = 255; Settings::Yend = 239;
  Settings::SizeMult = 2;
  memset(&RI, 0, sizeof(RI));
  RI.ROMType = ROM_INES; // deliberately not ROM_FDS: no FDS BIOS path
  RI.ConsoleType = CONSOLE_HVC;
  RI.InputType = INPUT_STANDARD;
  RI.PRGROMData = Doctor::prgram; RI.PRGROMSize = sizeof(Doctor::prgram);
  RI.PRGRAMData = Doctor::wram; RI.PRGRAMSize = sizeof(Doctor::wram);
  RI.CHRROMData = Doctor::chrram; RI.CHRROMSize = sizeof(Doctor::chrram);
  RI.CHRRAMData = Doctor::chrram; RI.CHRRAMSize = sizeof(Doctor::chrram);
  CPU::CPU[0] = new CPU::CPU_RP2A03(0, NES::CPU_RAM);
  CPU::CPU[1] = nullptr;
  PPU::PPU[0] = new PPU::PPU_RP2C02(0);
  PPU::PPU[1] = nullptr;
  APU::APU[0] = new APU::APU_RP2A03(0);
  APU::APU[1] = nullptr;
  APU::vgm = nullptr;
  MI = &Doctor::mapperInfo;
  MI2 = nullptr;
  for (int i = 0; i < 16; i++) {
    CPU::CPU[0]->PRGPointer[i] = dummyPage;
    CPU::CPU[0]->Readable[i] = TRUE;
    CPU::CPU[0]->Writable[i] = FALSE;
    PPU::PPU[0]->CHRPointer[i] = dummyPage;
    PPU::PPU[0]->Writable[i] = TRUE;
  }
  memset(&EI, 0, sizeof(EI));
  EI.SetCPUReadHandler = eiSetCPURead; EI.GetCPUReadHandler = eiGetCPURead;
  EI.SetCPUReadHandlerDebug = eiSetCPUReadDebug; EI.GetCPUReadHandlerDebug = eiGetCPUReadDebug;
  EI.SetCPUWriteHandler = eiSetCPUWrite; EI.GetCPUWriteHandler = eiGetCPUWrite;
  EI.SetPPUReadHandler = eiSetPPURead; EI.GetPPUReadHandler = eiGetPPURead;
  EI.SetPPUReadHandlerDebug = eiSetPPUReadDebug; EI.GetPPUReadHandlerDebug = eiGetPPUReadDebug;
  EI.SetPPUWriteHandler = eiSetPPUWrite; EI.GetPPUWriteHandler = eiGetPPUWrite;
  EI.SetPRGROMSize = eiNoopInt; EI.SetPRGRAMSize = eiNoopInt;
  EI.SetPRG_ROM4 = eiNoopIntInt; EI.SetPRG_ROM8 = eiNoopIntInt;
  EI.SetPRG_ROM16 = eiNoopIntInt; EI.SetPRG_ROM32 = eiNoopIntInt;
  EI.GetPRG_ROM4 = eiGetNeg;
  EI.SetPRG_RAM4 = eiNoopIntInt; EI.SetPRG_RAM8 = eiNoopIntInt;
  EI.SetPRG_RAM16 = eiNoopIntInt; EI.SetPRG_RAM32 = eiNoopIntInt;
  EI.GetPRG_RAM4 = eiGetNeg;
  EI.GetPRG_Ptr4 = eiGetPtr; EI.SetPRG_Ptr4 = eiSetPtr; EI.SetPRG_OB4 = eiNoopInt;
  EI.SetCHRROMSize = eiNoopInt; EI.SetCHRRAMSize = eiNoopInt;
  EI.SetCHR_ROM1 = eiNoopIntInt; EI.SetCHR_ROM2 = eiNoopIntInt;
  EI.SetCHR_ROM4 = eiNoopIntInt; EI.SetCHR_ROM8 = eiNoopIntInt;
  EI.GetCHR_ROM1 = eiGetNeg;
  EI.SetCHR_RAM1 = eiNoopIntInt; EI.SetCHR_RAM2 = eiNoopIntInt;
  EI.SetCHR_RAM4 = eiNoopIntInt; EI.SetCHR_RAM8 = eiNoopIntInt;
  EI.GetCHR_RAM1 = eiGetNeg;
  EI.SetCHR_NT1 = eiNoopIntInt; EI.GetCHR_NT1 = eiGetNeg;
  EI.GetCHR_Ptr1 = eiGetPtr; EI.SetCHR_Ptr1 = eiSetPtr; EI.SetCHR_OB1 = eiNoopInt;
  EI.Mirror_H = eiMirrorH; EI.Mirror_V = eiMirrorV; EI.Mirror_4 = eiMirror4;
  EI.Mirror_S0 = eiMirrorS0; EI.Mirror_S1 = eiMirrorS1; EI.Mirror_Custom = eiMirrorCustom;
  EI.SetIRQ = eiSetIRQ; EI.SetIRQ2 = eiSetIRQ2;
  EI.Set_SRAMSize = eiNoopInt;
  EI.DbgOut = eiDbgOut; EI.StatusOut = eiDbgOut;
  EI.SetPC = eiSetPC; EI.ForceReset = eiForceReset;
  EI.RegisterWindow = eiRegisterWindow; EI.UnregisterWindow = eiRegisterWindow;
  EI.StopCPU = eiStopCPU; EI.tapeOut = eiTapeOut; EI.tapeIn = eiTapeIn;
  EI.OpenBus = &CPU::CPU[0]->LastRead;
  EI.BootlegExpansionAudio = &Settings::BootlegExpansionAudio;
  EI.CleanN163 = &Settings::CleanN163;
  EI.cpuPC = &CPU::CPU[0]->PC;
  EI.cpuFI = &CPU::CPU[0]->FI;
  EI.keyState = Controllers::KeyState;
  EI.mouseState = &Controllers::MouseState;
  EI.ReadPRG = CPU::ReadPRG; EI.ReadPRGDebug = CPU::ReadPRG; EI.WritePRG = CPU::WritePRG;
  EI.ReadCHR = PPU::BusRead; EI.ReadCHRDebug = PPU::BusRead; EI.WriteCHR = PPU::BusWriteCHR;
  EI.ReadAPU = APU::IntRead; EI.ReadAPUDebug = APU::IntRead; EI.WriteAPU = APU::IntWrite;
  Sound::Init();
  machineReady = true;
  installHandlers();
}

static void installHandlers() {
  auto *cpu = CPU::CPU[0];
  cpu->GetHandlers();
  cpu->ReadHandler[0] = CPU::ReadRAM; cpu->ReadHandlerDebug[0] = CPU::ReadRAM;
  cpu->WriteHandler[0] = CPU::WriteRAM;
  cpu->ReadHandler[1] = CPU::ReadRAM; cpu->ReadHandlerDebug[1] = CPU::ReadRAM;
  cpu->WriteHandler[1] = CPU::WriteRAM;
  cpu->ReadHandler[2] = PPU::IntRead; cpu->ReadHandlerDebug[2] = PPU::IntRead;
  cpu->WriteHandler[2] = PPU::IntWrite;
  cpu->ReadHandler[3] = PPU::IntRead; cpu->ReadHandlerDebug[3] = PPU::IntRead;
  cpu->WriteHandler[3] = PPU::IntWrite;
  cpu->ReadHandler[4] = Doctor::cpuRead_reg; cpu->ReadHandlerDebug[4] = Doctor::cpuRead_reg;
  cpu->WriteHandler[4] = Doctor::cpuWrite_reg;
  cpu->ReadHandler[5] = Doctor::cpuRead_open; cpu->ReadHandlerDebug[5] = Doctor::cpuRead_open;
  cpu->WriteHandler[5] = Doctor::cpuWrite_open;
  cpu->ReadHandler[6] = Doctor::cpuRead_wram; cpu->ReadHandlerDebug[6] = Doctor::cpuRead_wram;
  cpu->WriteHandler[6] = Doctor::cpuWrite_wram;
  cpu->ReadHandler[7] = Doctor::cpuRead_wram; cpu->ReadHandlerDebug[7] = Doctor::cpuRead_wram;
  cpu->WriteHandler[7] = Doctor::cpuWrite_wram;
  PPU::PPU[0]->GetHandlers();
  Doctor::sync();
}

static void resetMachine(bool hard) {
  initMachine();
  installHandlers();
  if (hard) {
    memset(NES::CPU_RAM, 0, sizeof(NES::CPU_RAM));
    CPU::CPU[0]->PowerOn();
    PPU::PPU[0]->PowerOn();
    APU::APU[0]->PowerOn();
  }
  NES::SetRegion(Settings::REGION_NTSC);
  Doctor::latchGD = 0;
  Doctor::chrGD = 0;
  Doctor::tgdCounter = 0;
  Doctor::tgdTarget = 0;
  Doctor::sync();
  installHandlers();
  Doctor::sync();
  PPU::PPU[0]->Reset();
  APU::APU[0]->Reset();
  CPU::CPU[0]->Reset();
  Sound::clear();
}

// ---------------------------------------------------------------- HLE loader
struct DiskFile {
  std::string name;
  uint16_t addr = 0, size = 0;
  uint8_t type = 0;
  std::vector<uint8_t> data;
};
static bool parseSide(const std::vector<uint8_t>& side, std::vector<DiskFile>& out,
                      int& declared, std::string& err) {
  size_t off = 0;
  declared = -1;
  if (side.size() >= 3 && side[0] == 0 && side[1] == 0 && side[2] >= 0x80) {
    declared = side[2] & 0x7F;
    off = 3;
  } else if (side.size() >= 3) {
    size_t len = side[0] | (side[1] << 8) | (side[2] << 16);
    if (len + 3 == side.size()) off = 3; // Venus container
  }
  auto need = [&](size_t n) { return off + n <= side.size(); };
  if (!need(58) || side[off] != 1) { err = "唔係認得嘅磁碟格式（搵唔到 disk info block）"; return false; }
  off += 56 + 2;
  if (!need(4) || side[off] != 2) { err = "搵唔到 file amount block"; return false; }
  int filesLeft = side[off + 1];
  if (declared < 0) declared = filesLeft;
  off += 2 + 2;
  int count = 0;
  while (count < declared) {
    if (!need(18) || side[off] != 3) break;
    DiskFile f;
    f.name.assign((const char*)&side[off + 3], 8);
    f.addr = side[off + 11] | (side[off + 12] << 8);
    f.size = side[off + 13] | (side[off + 14] << 8);
    f.type = side[off + 15];
    off += 16 + 2;
    if (!need(1) || side[off] != 4) { err = "file header 之後搵唔到 data block"; return false; }
    off += 1;
    // Data length is decided by caller context for pure format; store the
    // maximum plausible span and let placement trim.  Here we must advance
    // exactly, so use header size first and adjust in a second pass below.
    size_t dataLen = f.size;
    // Pure-format substitution is applied by loadSides via a pre-scan of the
    // Doctor Header; parseSide receives it through a thread-local hack:
    extern int g_pureDataLenOverride(const DiskFile&, int);
    int overrideLen = g_pureDataLenOverride(f, filesLeft);
    if (filesLeft) filesLeft--;
    if (overrideLen >= 0) dataLen = (size_t)overrideLen;
    if (!need(dataLen + 2)) { err = "data block 超出檔案範圍"; return false; }
    f.data.assign(side.begin() + off, side.begin() + off + dataLen);
    off += dataLen + 2;
    if (f.addr == 0x4FFF && f.size == 8 && f.data.size() >= 8) {
      extern int pureFlag, pureMode;
      pureFlag = f.data[0];
      pureMode = f.data[1];
    }
    out.push_back(std::move(f));
    count++;
  }
  if (out.empty()) { err = "磁碟入面冇檔案"; return false; }
  return true;
}

// Pure-format data-length override, set during loadSides pre-scan.
int pureFlag = -1, pureMode = -1;
int g_pureDataLenOverride(const DiskFile& f, int filesLeft) {
  if (pureFlag < 0 || !(pureFlag & 0x80) || !filesLeft) return -1;
  if (f.addr == 0x4FFF && f.size == 8) return 8;
  if (f.type == 0) return 0x8000;
  if (f.type == 1) {
    int m = pureMode & 7;
    if (m == 4 || m == 5) return 0x8000;
    if (m == 6) return 0x4000;
    if (m == 7) return 0x2000;
    return f.size;
  }
  return -1;
}

static bool loadSides(const std::vector<std::vector<uint8_t>>& sides) {
  initMachine();
  Doctor::error.clear();
  if (sides.empty()) { Doctor::error = "未有磁碟檔案"; return false; }
  pureFlag = -1; pureMode = -1;
  std::vector<DiskFile> files;
  for (size_t s = 0; s < sides.size(); s++) {
    std::vector<DiskFile> sideFiles;
    int declared = 0;
    std::string err;
    if (!parseSide(sides[s], sideFiles, declared, err)) {
      Doctor::error = "第 " + std::to_string(s + 1) + " 面：" + err;
      pureFlag = -1;
      return false;
    }
    files.insert(files.end(), sideFiles.begin(), sideFiles.end());
  }
  pureFlag = -1;
  const DiskFile* header = nullptr;
  for (auto& f : files)
    if (f.addr == 0x4FFF && f.size == 8 && f.data.size() >= 8) header = &f;
  if (!header) {
    Doctor::error = "搵唔到博士 header（唔係博士磁碟？）";
    return false;
  }
  uint8_t flag = header->data[0];
  uint8_t modeByte = header->data[1];
  bool pure = flag & 0x80;
  memset(Doctor::prgram, 0, sizeof(Doctor::prgram));
  memset(Doctor::chrram, 0, sizeof(Doctor::chrram));
  memset(Doctor::wram, 0, sizeof(Doctor::wram));
  memset(Doctor::cache, 0, sizeof(Doctor::cache));
  Doctor::modeGD = modeByte >> 5;
  Doctor::mirroring = (modeByte & 0x10) ? 3 : 2;
  Doctor::protectPRG = true;
  Doctor::lockCHR = false;
  Doctor::latchGD = 0;
  Doctor::chrGD = 0;
  Doctor::prgModeMC = false;
  Doctor::prgModeTGD = false;
  Doctor::chrModeTGD = false;
  Doctor::mapARAM = false;
  Doctor::bankWRAM = 3;
  Doctor::val43FF = 0;
  Doctor::prgLoad = 0;
  for (int i = 0; i < 8; i++) Doctor::chrTGD[i] = (uint8_t)i;
  Doctor::prgGD[0] = 12; Doctor::prgGD[1] = 13; Doctor::prgGD[2] = 14; Doctor::prgGD[3] = 15;
  Doctor::prgMC[0] = 12; Doctor::prgMC[1] = 13; Doctor::prgMC[2] = 14; Doctor::prgMC[3] = 15;

  int cpuChunk = (Doctor::modeGD >= 5) ? 3 : 0;
  int maxCpuChunk = cpuChunk;
  int chrBank = 0;
  bool trainer = false;
  bool trainerEntry = false;
  // Bank-encoded sets encode the 32 KB chunk in the type field
  // (chunk i => type i*0x10), including chunk 0 as type 0x00.
  // Doctor Header flag bit 7 clear means bank-encoded (0x00 no
  // trainer, 0x40 trainer); bit 7 set means pure/sequential size
  // substitution (0x80 pure, 0xC0 sequential + trainer).  Keying
  // detection off a type >= 0x10 file instead misplaced the second
  // 16 KB half of single-chunk (32 KB PRG) sets such as Adventures
  // of Lolo 2 into chunk 1, leaving the fixed bank empty and the
  // reset vector pointing at 00 00 (grey screen, PC=0).
  bool bankEncoded = !pure;
  for (auto& f : files) {
    if (&f == header) continue;
    if ((f.type == 5 && f.addr >= 0x6000) ||
        (f.addr >= 0x6000 && f.addr < 0x8000 && f.data.size() <= 0x2000)) {
      size_t dst = f.addr - 0x6000;
      if (dst + f.data.size() <= sizeof(Doctor::wram))
        memcpy(Doctor::wram + dst, f.data.data(), f.data.size());
      if (f.type == 5 || f.addr == 0x7000) trainer = true;
      // Trainer jump table: $7000 = NMI entry, $7003 = boot/init entry
      // the BIOS transfers control to after loading (archive convention).
      if (f.addr == 0x7000 && f.data.size() >= 6 && f.data[3] == 0x4C)
        trainerEntry = true;
      continue;
    }
    if (!pure && (f.type & 1) && f.data.size() >= 0x4000) {
      // Bank-encoded CHR: type-1 is the CHR offset in 4 KB units
      // (32 KB files: types 01,09,11,19...; 16 KB files: 01,05,09,0D...).
      size_t dst = (size_t)(f.type - 1) * 0x1000;
      if (dst + f.data.size() <= sizeof(Doctor::chrram))
        memcpy(Doctor::chrram + dst, f.data.data(), f.data.size());
      continue;
    }
    if (f.type == 1) {
      size_t dst = (size_t)chrBank * 0x2000;
      if (dst + f.data.size() <= sizeof(Doctor::chrram))
        memcpy(Doctor::chrram + dst, f.data.data(), f.data.size());
      chrBank += (int)((f.data.size() + 0x1FFF) / 0x2000);
      continue;
    }
    if (f.type == 2) continue; // VRAM/nametable file: not used by Doctor loads
    // CPU file
    if (f.addr < 0x8000 && f.data.size() < 0x8000) {
      if (f.addr >= 0x6000) {
        size_t dst = f.addr - 0x6000;
        if (dst + f.data.size() <= sizeof(Doctor::wram))
          memcpy(Doctor::wram + dst, f.data.data(), f.data.size());
      }
      continue;
    }
    int chunk = cpuChunk;
    if (bankEncoded) chunk = f.type >> 4;
    size_t dst = (size_t)chunk * 0x8000 + (f.addr == 0xC000 ? 0x4000 : 0);
    if (dst + f.data.size() <= sizeof(Doctor::prgram))
      memcpy(Doctor::prgram + dst, f.data.data(), f.data.size());
    if (chunk > maxCpuChunk) maxCpuChunk = chunk;
    cpuChunk = chunk + 1;
  }
  if (trainer) {
    // Trainer-class: start in MC banking with the last loaded 32K chunk
    // mapped at $8000 so the patched reset/NMI vectors (often into the
    // trainer at $7000) are reachable.  Best-effort: the BIOS entry
    // sequence for this class is not fully known.
    Doctor::prgModeMC = true;
    Doctor::prgModeTGD = true;
    int lastChunk = maxCpuChunk;
    if (lastChunk > 15) lastChunk = 15;
    for (int i = 0; i < 4; i++) Doctor::prgMC[i] = (uint8_t)(lastChunk * 4 + i);
  }
  Doctor::gameMode = true;
  Doctor::loaded = true;
  char buf[160];
  snprintf(buf, sizeof(buf), "已載入 %zu 面、%zu 個檔案（mode %d%s%s）",
           sides.size(), files.size(), Doctor::modeGD,
           (pure && !trainer) ? "，純格式" : "，trainer 類",
           Doctor::mirroring == 3 ? "，橫向" : "，直向");
  Doctor::status = buf;
  resetMachine(true);
  if (trainerEntry) {
    // The BIOS does not jump straight to the game reset vector for
    // trainer-class disks: it first transfers control to the trainer
    // boot/init entry at $7003, which enables TGD PRG/CHR banking
    // ($4411 |= 0xC0), builds IRQ counter tables in WRAM, sets the mode
    // register, then either RTSes (BIOS then enters the game) or jumps
    // into the game itself.  Skipping it leaves CHR banking and the
    // MMC3-style IRQ split uninitialised (Rockman 3 garbled title).
    // Emulate that entry here with a sentinel return address.
    auto* cpu = CPU::CPU[0];
    uint16_t resetPC = cpu->PC;
    const uint16_t sentinel = 0x7FFF;
    cpu->SP = 0xFF;
    NES::CPU_RAM[0x01FF] = (uint8_t)((sentinel - 1) >> 8);
    NES::CPU_RAM[0x01FE] = (uint8_t)((sentinel - 1) & 0xFF);
    cpu->SP = 0xFD;
    cpu->A = cpu->X = cpu->Y = 0;
    cpu->PC = 0x7003;
    uint64_t startCycle = cpu->CycleCount;
    while (cpu->PC != sentinel &&
           cpu->CycleCount - startCycle < 300000)
      cpu->ExecOp();
    if (cpu->PC == sentinel) cpu->PC = resetPC;
    // If the entry jumped into the game itself, leave the CPU where it
    // is; the frontend simply continues from there.
  }
  return true;
}

static bool loadNES(const uint8_t* data, size_t len) {
  initMachine();
  Doctor::error.clear();
  if (len < 16 || memcmp(data, "NES\x1A", 4)) {
    Doctor::error = "唔係 iNES 檔案";
    return false;
  }
  int prg16 = data[4], chr8 = data[5];
  int mapper = (data[6] >> 4) | (data[7] & 0xF0);
  bool horizontal = data[6] & 1;
  bool trainer512 = data[6] & 4;
  size_t off = 16 + (trainer512 ? 512 : 0);
  size_t prgSize = (size_t)prg16 * 16384, chrSize = (size_t)chr8 * 8192;
  if (off + prgSize > len) { Doctor::error = "檔案太短"; return false; }
  const uint8_t* prg = data + off;
  const uint8_t* chr = data + off + prgSize;
  if (off + prgSize + chrSize > len) chrSize = len - off - prgSize;
  memset(Doctor::prgram, 0, sizeof(Doctor::prgram));
  memset(Doctor::chrram, 0, sizeof(Doctor::chrram));
  memset(Doctor::wram, 0, sizeof(Doctor::wram));
  Doctor::mirroring = horizontal ? 3 : 2;
  Doctor::protectPRG = true;
  Doctor::lockCHR = false;
  Doctor::latchGD = 0; Doctor::chrGD = 0;
  Doctor::prgModeMC = Doctor::prgModeTGD = Doctor::chrModeTGD = false;
  Doctor::mapARAM = false;
  for (int i = 0; i < 8; i++) Doctor::chrTGD[i] = (uint8_t)i;
  auto putPRG = [&](int chunk, const uint8_t* src, size_t n) {
    memcpy(Doctor::prgram + (size_t)chunk * 0x8000, src, std::min(n, (size_t)0x8000));
  };
  auto putCHR = [&](int bank, const uint8_t* src, size_t n) {
    memcpy(Doctor::chrram + (size_t)bank * 0x2000, src, std::min(n, (size_t)0x2000));
  };
  switch (mapper) {
    case 0:
      Doctor::modeGD = 7;
      if (prgSize <= 16384) { putPRG(3, prg, prgSize); putPRG(3, prg, prgSize); memcpy(Doctor::prgram + 3 * 0x8000 + 0x4000, prg, 16384); }
      else putPRG(3, prg, 32768);
      if (chrSize) putCHR(0, chr, chrSize);
      break;
    case 2:
      if (prgSize > 131072) { Doctor::modeGD = 2; for (int i = 0; i < 8 && i * 0x8000 < (int)prgSize; i++) putPRG(i, prg + i * 0x8000, prgSize - i * 0x8000); }
      else { Doctor::modeGD = 0; for (int i = 0; i < 4; i++) putPRG(i, prg + (i * 0x8000) % prgSize, std::min(prgSize, (size_t)0x8000)); }
      break;
    case 3:
      Doctor::modeGD = chrSize > 16384 ? 5 : 6;
      putPRG(3, prg, std::min(prgSize, (size_t)0x8000));
      for (int i = 0; i * 0x2000 < (int)chrSize && i < 4; i++) putCHR(i, chr + i * 0x2000, chrSize - i * 0x2000);
      break;
    case 66:
      Doctor::modeGD = 4;
      for (int i = 0; i < 4 && i * 0x8000 < (int)prgSize; i++) putPRG(i, prg + i * 0x8000, prgSize - i * 0x8000);
      for (int i = 0; i * 0x2000 < (int)chrSize && i < 4; i++) putCHR(i, chr + i * 0x2000, chrSize - i * 0x2000);
      break;
    case 70: case 152:
      Doctor::modeGD = 1;
      for (int i = 0; i < 4; i++) putPRG(i, prg + (i * 0x8000) % prgSize, std::min(prgSize, (size_t)0x8000));
      for (int i = 0; i < 4; i++) if (chrSize) putCHR(i, chr + (i * 0x2000) % chrSize, std::min(chrSize, (size_t)0x2000));
      break;
    case 87:
      Doctor::modeGD = 6;
      putPRG(3, prg, std::min(prgSize, (size_t)0x8000));
      for (int i = 0; i * 0x2000 < (int)chrSize && i < 2; i++) putCHR(i, chr + i * 0x2000, chrSize - i * 0x2000);
      break;
    case 180:
      Doctor::modeGD = 3;
      for (int i = 0; i < 8; i++) putPRG(i, prg + (i * 0x8000) % prgSize, std::min(prgSize, (size_t)0x8000));
      break;
    default:
      Doctor::error = "呢個 mapper（" + std::to_string(mapper) + "）未支援直接載入；請用轉換好嘅磁碟檔案";
      return false;
  }
  Doctor::gameMode = true;
  Doctor::loaded = true;
  Doctor::status = "已載入 .nes（mapper " + std::to_string(mapper) + "）";
  resetMachine(true);
  return true;
}

// ---------------------------------------------------------------- public API
static const uint8_t nesPalette[64][3] = {
  {0x7C,0x7C,0x7C},{0x00,0x00,0xFC},{0x00,0x00,0xBC},{0x44,0x28,0xBC},
  {0x94,0x00,0x84},{0xA8,0x00,0x20},{0xA8,0x10,0x00},{0x88,0x14,0x00},
  {0x50,0x30,0x00},{0x00,0x78,0x00},{0x00,0x68,0x00},{0x00,0x58,0x00},
  {0x00,0x40,0x58},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},
  {0xBC,0xBC,0xBC},{0x00,0x78,0xF8},{0x00,0x58,0xF8},{0x68,0x44,0xFC},
  {0xD8,0x00,0xCC},{0xE4,0x00,0x58},{0xF8,0x38,0x00},{0xE4,0x5C,0x10},
  {0xAC,0x7C,0x00},{0x00,0xB8,0x00},{0x00,0xA8,0x00},{0x00,0xA8,0x44},
  {0x00,0x88,0x88},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},
  {0xF8,0xF8,0xF8},{0x3C,0xBC,0xFC},{0x68,0x88,0xFC},{0x98,0x78,0xF8},
  {0xF8,0x78,0xF8},{0xF8,0x58,0x98},{0xF8,0x78,0x58},{0xFC,0xA0,0x44},
  {0xF8,0xB8,0x00},{0xB8,0xF8,0x18},{0x58,0xD8,0x54},{0x58,0xF8,0x98},
  {0x00,0xE8,0xD8},{0x78,0x78,0x78},{0x00,0x00,0x00},{0x00,0x00,0x00},
  {0xFC,0xFC,0xFC},{0xA4,0xE4,0xFC},{0xB8,0xB8,0xF8},{0xD8,0xB8,0xF8},
  {0xF8,0xB8,0xF8},{0xF8,0xA4,0xC0},{0xF0,0xD0,0xB0},{0xFC,0xE0,0xA8},
  {0xF8,0xD8,0x78},{0xD8,0xF8,0x78},{0xB8,0xF8,0xB8},{0xB8,0xF8,0xD8},
  {0x00,0xFC,0xFC},{0xF8,0xD8,0xF8},{0x00,0x00,0x00},{0x00,0x00,0x00},
};
static void convertFrame() {
  auto *ppu = PPU::PPU[0];
  for (int y = 0; y < 240; y++) {
    for (int x = 0; x < 256; x++) {
      // TV overscan: outer 8 pixels are not shown on a real TV (games
      // leave scroll-streaming garbage there, e.g. Empire Strikes Back
      // cave). Clip to black like jsnes clipToTvSize / a CRT.
      if (y < 8 || y >= 232 || x < 8 || x >= 248) {
        uint8_t* dst = &rgba[(y * 256 + x) * 4];
        dst[0] = dst[1] = dst[2] = 0; dst[3] = 255;
        continue;
      }
      unsigned short v = ppu->DrawArray[y * 341 + (x + 16)];
      int idx = v & 0x3F;
      int emphasis = (v >> 6) & 7;
      uint8_t r = nesPalette[idx][0], g = nesPalette[idx][1], b = nesPalette[idx][2];
      if (emphasis & 1) { g = g * 3 / 4; b = b * 3 / 4; }
      if (emphasis & 2) { r = r * 3 / 4; b = b * 3 / 4; }
      if (emphasis & 4) { r = r * 3 / 4; g = g * 3 / 4; }
      uint8_t* dst = &rgba[(y * 256 + x) * 4];
      dst[0] = r; dst[1] = g; dst[2] = b; dst[3] = 255;
    }
  }

}

// Direct runtime replacement of the BIOS boot logo: patch the in-memory
// copy of the supplied BIOS (the user's file is never modified) so the
// BIOS itself draws VGHK-TEST.  No framebuffer overlay, so nothing can
// flicker through.  Layout verified against the supplied FDS BIOS:
// the sign's nametable rows 9-12, cols 6-25 are stored verbatim at BIOS
// offsets 0x16A3/0x16BA/0x16D1/0x16E8 (each preceded by 21 xx 14, a PPU
// address+length), and BG tiles 0x30-0x6C are copied verbatim from BIOS
// offset 0x1735 to CHR $1300.  Tile 0x24 is the solid sign background
// (colour 3); letters are colour 2 with a colour-1 shadow, matching the
// original logo's palette use, so the colour cycling still works.
// Only applied when the original nametable signature matches exactly;
// any other BIOS is left completely untouched.
static void patchBiosLogo() {
  static const uint8_t origNT[4][20] = {
    {0x30,0x34,0x38,0x3B,0x3F,0x24,0x24,0x47,0x4B,0x24,0x24,0x24,0x24,0x24,0x24,0x5D,0x61,0x24,0x24,0x28},
    {0x31,0x35,0x32,0x3C,0x40,0x43,0x46,0x48,0x4C,0x4E,0x51,0x3C,0x54,0x57,0x5A,0x5E,0x62,0x65,0x68,0x6B},
    {0x32,0x36,0x39,0x3D,0x41,0x44,0x32,0x49,0x4D,0x4F,0x52,0x3D,0x55,0x58,0x5B,0x5F,0x63,0x66,0x69,0x6C},
    {0x33,0x37,0x3A,0x3E,0x42,0x45,0x33,0x4A,0x45,0x50,0x53,0x3E,0x56,0x59,0x5C,0x60,0x64,0x67,0x6A,0x24},
  };
  static const int ntOff[4] = {0x16A3, 0x16BA, 0x16D1, 0x16E8};
  for (int r = 0; r < 4; r++) {
    const uint8_t* pre = &Doctor::bios[ntOff[r] - 3];
    if (pre[0] != 0x21 || pre[1] != 0x26 + 0x20 * r || pre[2] != 0x14) return;
    if (memcmp(&Doctor::bios[ntOff[r]], origNT[r], 20)) return;
  }
  // Bitmap 160x32 (20x4 tiles): 5x7 glyphs scaled 3x4, gap 2, centred.
  static const char* glyphs[][7] = {
    {"10001","10001","10001","10001","10001","01010","00100"}, // V
    {"01110","10001","10000","10111","10001","10001","01110"}, // G
    {"10001","10001","10001","11111","10001","10001","10001"}, // H
    {"10001","10010","10100","11000","10100","10010","10001"}, // K
    {"00000","00000","00000","11111","00000","00000","00000"}, // -
    {"11111","00100","00100","00100","00100","00100","00100"}, // T
    {"11111","10000","10000","11110","10000","10000","11111"}, // E
    {"01111","10000","10000","01110","00001","00001","11110"}, // S
  };
  static const int text[] = {0,1,2,3,4,5,6,7,5}; // VGHK-TEST
  static uint8_t bm[32][160];
  for (int y = 0; y < 32; y++) for (int x = 0; x < 160; x++) bm[y][x] = 3;
  // x0 is one pixel right of exact centre: at exact centre the bitmap
  // dedupes to 62 tiles, one more than the 61 slots available, which
  // left the final T's bottom cell unpatched (garbled).  Shifted, it
  // dedupes to exactly 61.
  const int sx = 3, sy = 4, gap = 2, x0 = (160 - (9 * 5 * sx + 8 * gap)) / 2 + 1, y0 = 2;
  for (int i = 0; i < 9; i++)
    for (int gy = 0; gy < 7; gy++)
      for (int gx = 0; gx < 5; gx++)
        if (glyphs[text[i]][gy][gx] == '1')
          for (int dy = 0; dy < sy; dy++)
            for (int dx = 0; dx < sx; dx++) {
              int x = x0 + i * (5 * sx + gap) + gx * sx + dx;
              int y = y0 + gy * sy + dy;
              if (y + 1 < 32 && x + 1 < 160 && bm[y + 1][x + 1] == 3) bm[y + 1][x + 1] = 1;
              bm[y][x] = 2;
            }
  // Dedupe tiles; blank tiles reuse 0x24, the rest take 0x30..0x6C
  // (61 tiles available, this bitmap needs exactly 61).  Build the
  // tile set and nametable first and only write into the BIOS once
  // everything fits, so an over-budget bitmap can never leave a
  // half-patched logo behind.
  static uint8_t tiles[61][16];
  static uint8_t newNT[4][20];
  int nTiles = 0;
  for (int ty = 0; ty < 4; ty++)
    for (int tx = 0; tx < 20; tx++) {
      uint8_t t[16] = {0};
      bool blank = true;
      for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
          int v = bm[ty * 8 + y][tx * 8 + x];
          if (v != 3) blank = false;
          if (v & 1) t[y] |= 0x80 >> x;
          if (v & 2) t[8 + y] |= 0x80 >> x;
        }
      if (blank) { newNT[ty][tx] = 0x24; continue; }
      int idx = -1;
      for (int i = 0; i < nTiles; i++)
        if (!memcmp(tiles[i], t, 16)) { idx = i; break; }
      if (idx < 0) {
        if (nTiles >= 61) return; // over budget: BIOS untouched
        idx = nTiles++;
        memcpy(tiles[idx], t, 16);
      }
      newNT[ty][tx] = (uint8_t)(0x30 + idx);
    }
  for (int i = 0; i < nTiles; i++)
    memcpy(&Doctor::bios[0x1735 + i * 16], tiles[i], 16);
  for (int ty = 0; ty < 4; ty++)
    memcpy(&Doctor::bios[ntOff[ty]], newNT[ty], 20);
}

extern "C" {
void gd_init() { initMachine(); }
void gd_clear_sides() { pendingSides.clear(); }
void gd_add_side(const uint8_t* data, int len) {
  pendingSides.emplace_back(data, data + len);
}
int gd_load_sides() { return loadSides(pendingSides) ? 1 : 0; }
int gd_load_nes(const uint8_t* data, int len) { return loadNES(data, (size_t)len) ? 1 : 0; }

int gd_set_bios(const uint8_t* data, int len) {
  initMachine();
  if (len < 8192) { Doctor::error = "BIOS 太細（要 8KB）"; return 0; }
  memcpy(Doctor::bios, data + (len - 8192), 8192);
  {
    uint32_t crc = 0xFFFFFFFFu;
    for (int i = 0; i < 8192; i++) {
      crc ^= Doctor::bios[i];
      for (int k = 0; k < 8; k++) crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1)));
    }
    crc ^= 0xFFFFFFFFu;
    Doctor::biosIsFDS = (crc == 0x5E607DCFu || crc == 0x4DF24A6Cu || crc == 0x1C7AE5D5u);
  }
  patchBiosLogo();
  Doctor::haveBIOS = true;
  Doctor::status = "BIOS 已載入（8KB）";
  return 1;
}
int gd_have_bios() { return Doctor::haveBIOS ? 1 : 0; }
int gd_game_mode() { return Doctor::gameMode ? 1 : 0; }
int gd_bios_boot() {
  initMachine();
  if (!Doctor::haveBIOS) { Doctor::error = "未有 BIOS"; return 0; }
  memset(Doctor::prgram, 0, sizeof(Doctor::prgram));
  memset(Doctor::chrram, 0, sizeof(Doctor::chrram));
  memset(Doctor::wram, 0, sizeof(Doctor::wram));
  memset(Doctor::cache, 0, sizeof(Doctor::cache));
  Doctor::modeGD = 4; Doctor::mirroring = 3; Doctor::protectPRG = false;
  Doctor::lockCHR = false; Doctor::latchGD = 0; Doctor::chrGD = 0;
  Doctor::prgModeMC = Doctor::prgModeTGD = Doctor::chrModeTGD = false;
  Doctor::mapARAM = false; Doctor::bankWRAM = 3; Doctor::val43FF = 0; Doctor::prgLoad = 0;
  for (int i = 0; i < 8; i++) Doctor::chrTGD[i] = (uint8_t)i;
  Doctor::gameMode = false;
  Doctor::takeoverPending = false;
  Doctor::awaitingSide = false;
  Doctor::takeoverSides.clear();
  FDSDrive::rewindToStart();
  Doctor::loaded = true;
  Doctor::status = FDSDrive::inserted ? "BIOS 模式，碟已入" : "BIOS 模式";
  resetMachine(true);
  return 1;
}
static uint16_t fdsCRC(const uint8_t* d, size_t n) {
  int crc = 0;
  auto add = [&](uint8_t v){ crc |= v << 16; for (int i=0;i<8;i++){ if(crc&1)crc^=0x10810; crc>>=1; } };
  add(0x80); for (size_t i=0;i<n;i++) add(d[i]); add(0); add(0);
  return crc & 0xFFFF;
}
int gd_insert_disk(const uint8_t* data, int len) {
  initMachine();
  if (len <= 0) { Doctor::error = "空檔案"; return 0; }
  std::vector<uint8_t> side(data, data + len);
  if (Doctor::awaitingSide) {
    Doctor::takeoverSides.push_back(side);
    if ((int)Doctor::takeoverSides.size() > Doctor::insertedFinal) {
      Doctor::awaitingSide = false;
      return loadSides(Doctor::takeoverSides) ? 1 : 0;
    }
    Doctor::status = "請入下一面磁碟（已收 " +
      std::to_string(Doctor::takeoverSides.size()) + "/" +
      std::to_string(Doctor::insertedFinal + 1) + " 面）";
    return 1;
  }
  // Manual one-by-one flow: the user may eject/insert the next side before
  // the BIOS has finished reading side A (logo takes seconds).  Queue such
  // sides instead of replacing the stream the BIOS is still reading.
  if (Doctor::haveBIOS && !Doctor::gameMode && Doctor::biosIsFDS &&
      Doctor::insertedDoctor && FDSDrive::inserted &&
      Doctor::insertedFinal > 0 &&
      (int)Doctor::takeoverSides.size() < Doctor::insertedFinal) {
    Doctor::takeoverSides.push_back(side);
    Doctor::status = "已排隊下一面（連第一面共 " +
      std::to_string(Doctor::takeoverSides.size() + 1) + "/" +
      std::to_string(Doctor::insertedFinal + 1) + " 面）";
    return 1;
  }
  // Raw FDS side image (65500 bytes, blocks without gaps/CRC): parse the
  // blocks below like a Doctor side, just without the 2-byte trailers.
  bool rawSide = (len == 65500);
  size_t off = 0;
  if (len >= 3 && side[0]==0 && side[1]==0 && side[2]>=0x80) off = 3;
  else if (len >= 3) { size_t l = side[0]|(side[1]<<8)|(side[2]<<16); if (l + 3 == (size_t)len) off = 3; }
  if (rawSide) off = 0;
  if (off + 58 > side.size() || side[off] != 1) { Doctor::error = "唔係認得嘅磁碟格式"; return 0; }
  // Pre-scan Doctor header for pure-format sizes.
  int pFlag = -1, pMode = -1;
  {
    size_t o = off + 58 + 4; int declared = (off==3 && side[2]>=0x80) ? (side[2]&0x7F) : 99;
    for (int c=0;c<declared && o+18<=side.size() && side[o]==3;c++){
      uint16_t addr = side[o+11]|(side[o+12]<<8); uint16_t sz = side[o+13]|(side[o+14]<<8);
      o += 18; if (o>=side.size()||side[o]!=4) break; o++;
      size_t dl = sz;
      if (pFlag>=0 && (pFlag&0x80)) { if (addr==0x4FFF&&sz==8) dl=8; else if (side[o-18+15]==0) dl=0x8000; }
      if (addr==0x4FFF && sz==8 && o+8<=side.size()) { pFlag=side[o]; pMode=side[o+1]; }
      o += dl + 2;
    }
  }
  Doctor::insertedSide = side;
  Doctor::takeoverSides.clear();
  Doctor::insertedDoctor = (pFlag >= 0);
  Doctor::insertedFinal = 0;
  if (pFlag >= 0) {
    // Doctor header data: flag, mode, catalogue[5], final (sides-1).
    size_t o = off + 58 + 4;
    int declared = (off==3 && side[2]>=0x80) ? (side[2]&0x7F) : 99;
    for (int c=0;c<declared && o+18<=side.size() && side[o]==3;c++){
      uint16_t addr = side[o+11]|(side[o+12]<<8); uint16_t sz = side[o+13]|(side[o+14]<<8);
      o += 18; if (o>=side.size()||side[o]!=4) break; o++;
      if (addr==0x4FFF && sz==8 && o+8<=side.size()) Doctor::insertedFinal = side[o+7];
      size_t dl = sz;
      if (pFlag&0x80) { if (addr==0x4FFF&&sz==8) dl=8; else if (side[o-18+15]==0) dl=0x8000; }
      o += dl + (rawSide ? 0 : 2);
    }
  }
  // Initial gap: BIOS WaitForRdy + Delay(267ms) + CheckBlkType Delay(5ms)
  // advance the head ~3260 byte-times before it starts looking for the
  // $80 start mark, so the first gap must be longer than that (typical
  // real disks: ~28300 bits = ~3538 bytes).  A short gap makes the BIOS
  // land inside block 1 and report ERR.22 (block type 1 expected).
  std::vector<uint8_t> stream(3600, 0);
  int filesLeft = -1; uint16_t hdrSize = 0; uint8_t hdrType = 0; uint16_t hdrAddr = 0;
  while (off < side.size()) {
    uint8_t type = side[off];
    size_t blen = 0;
    if (type == 1) blen = 56;
    else if (type == 2) { blen = 2; if (off+1<side.size()) filesLeft = side[off+1]; }
    else if (type == 3) { blen = 16; if (off+15<side.size()){ hdrAddr=side[off+11]|(side[off+12]<<8); hdrSize=side[off+13]|(side[off+14]<<8); hdrType=side[off+15]; } }
    else if (type == 4) {
      blen = 1 + hdrSize;
      if (pFlag >= 0 && (pFlag & 0x80) && filesLeft > 0) {
        if (hdrAddr == 0x4FFF && hdrSize == 8) blen = 1 + 8;
        else if (hdrType == 0) blen = 1 + 0x8000;
        else if (hdrType == 1) { int m=pMode&7; blen = 1 + ((m==4||m==5)?0x8000:m==6?0x4000:m==7?0x2000:hdrSize); }
      }
      if (filesLeft > 0) filesLeft--;
    } else break;
    size_t trailer = rawSide ? 0 : 2;
    if (off + blen + trailer > side.size()) break;
    stream.push_back(0x80);
    stream.insert(stream.end(), side.begin()+off, side.begin()+off+blen);
    uint16_t crc = fdsCRC(&side[off], blen);
    stream.push_back(crc & 0xFF); stream.push_back(crc >> 8);
    stream.insert(stream.end(), 125, 0);
    off += blen + trailer;
    if (type == 4 && filesLeft == 0 && (off>=side.size() || side[off] < 1 || side[off] > 5)) break;
  }
  if (stream.size() <= 3600) { Doctor::error = "磁碟解析失敗"; return 0; }
  if (stream.size() < 75500) stream.resize(75500, 0);
  FDSDrive::insert(stream);
  Doctor::status = "已入碟";
  return 1;
}
void gd_eject_disk() {
  // Ejecting between sides is the normal manual flow: it must not cancel
  // a takeover that is waiting for the next side.
  if (Doctor::awaitingSide) {
    FDSDrive::eject();
    Doctor::status = "請入下一面磁碟（已收 " +
      std::to_string(Doctor::takeoverSides.size()) + "/" +
      std::to_string(Doctor::insertedFinal + 1) + " 面）";
    return;
  }
  bool wasBiosLoading = Doctor::haveBIOS && !Doctor::gameMode && Doctor::insertedDoctor;
  FDSDrive::eject();
  Doctor::takeoverSides.clear();
  Doctor::insertedDoctor = false;
  Doctor::takeoverPending = false;
  if (wasBiosLoading) {
    // Ejected mid-BIOS-load with nothing queued: restart the BIOS cleanly
    // so a fresh side A can be inserted (the half-read load is unusable).
    gd_bios_boot();
    Doctor::status = "已蚊碟，BIOS 等入碟";
  } else Doctor::status = "已蚊碟";
}
int gd_disk_inserted() { return FDSDrive::inserted ? 1 : 0; }

void gd_reset() { if (Doctor::loaded) { if (Doctor::haveBIOS && !Doctor::gameMode) { gd_bios_boot(); } else resetMachine(false); } }
void gd_hard_reset() { if (Doctor::loaded) resetMachine(true); }
int gd_loaded() { return Doctor::loaded ? 1 : 0; }
const char* gd_status() { return Doctor::status.c_str(); }
const char* gd_error() { return Doctor::error.c_str(); }
void gd_set_buttons(int port, int buttons) { Controllers::SetButtons(port, (unsigned char)buttons); }
int gd_run_frame() {
  if (!Doctor::loaded) return 0;
  if (Doctor::takeoverPending) {
    Doctor::takeoverPending = false;
    Doctor::takeoverSides.insert(Doctor::takeoverSides.begin(), Doctor::insertedSide);
    if ((int)Doctor::takeoverSides.size() <= Doctor::insertedFinal) {
      Doctor::awaitingSide = true;
      FDSDrive::eject();
      Doctor::status = "請入下一面磁碟（已收 " +
        std::to_string(Doctor::takeoverSides.size()) + "/" +
        std::to_string(Doctor::insertedFinal + 1) + " 面）";
      convertFrame();
      return 0;
    }
    loadSides(Doctor::takeoverSides);
  }
  if (Doctor::awaitingSide) { convertFrame(); return 0; }
  uint32_t start = GFX::frameCount;
  uint64_t startCycle = CPU::CPU[0]->CycleCount;
  while (GFX::frameCount == start && CPU::CPU[0]->CycleCount - startCycle < 60000 &&
         !Doctor::takeoverPending)
    CPU::CPU[0]->ExecOp();
  convertFrame();
  return (int)(GFX::frameCount - start);
}
const uint8_t* gd_framebuffer() { return rgba; }
const float* gd_audio_data() { return Sound::data(); }
int gd_audio_length() { return Sound::length(); }
void gd_audio_clear() { Sound::clear(); }
int gd_pc() { return CPU::CPU[0] ? CPU::CPU[0]->PC : 0; }
int gd_frame_count() { return (int)GFX::frameCount; }
int gd_mode() { return Doctor::modeGD; }
void gd_debug_state() {
  auto* ppu = PPU::PPU[0];
  if (FILE* f = fopen("/tmp/gd-vram.bin", "wb")) { fwrite(ppu->VRAM, 1, sizeof(ppu->VRAM), f); fclose(f); }
  if (FILE* f = fopen("/tmp/gd-chrram.bin", "wb")) { fwrite(Doctor::chrram, 1, sizeof(Doctor::chrram), f); fclose(f); }
  if (FILE* f = fopen("/tmp/gd-palette.bin", "wb")) { fwrite(ppu->Palette, 1, 32, f); fclose(f); }
  if (FILE* f = fopen("/tmp/gd-oam.bin", "wb")) { fwrite(ppu->Sprite, 1, 256, f); fclose(f); }
  fprintf(stderr, "PPU ctrl=%02X mask=%02X status=%02X VRAMAddr=%04X\n",
          ppu->Reg2000, ppu->Reg2001, ppu->Reg2002, ppu->VRAMAddr);
  fprintf(stderr, "palette:");
  for (int i = 0; i < 32; i++) fprintf(stderr, " %02X", ppu->Palette[i]);
  fprintf(stderr, "\n");
  for (int v = 0; v < 4; v++) {
    int nz = 0; for (int i = 0; i < 0x400; i++) if (ppu->VRAM[v][i]) nz++;
    fprintf(stderr, "VRAM%d nonzero=%d first64:", v, nz);
    for (int i = 0; i < 64; i++) fprintf(stderr, " %02X", ppu->VRAM[v][i]);
    fprintf(stderr, "\n");
  }
  int onz = 0; for (int i = 0; i < 256; i++) if (ppu->Sprite[i]) onz++;
  fprintf(stderr, "OAM nonzero=%d first32:", onz);
  for (int i = 0; i < 32; i++) fprintf(stderr, " %02X", ppu->Sprite[i]);
  fprintf(stderr, "\nDoctor mode=%d mirror=%d chrMode=%d prgTGD=%d prgMC=%d,%d,%d,%d chrTGD=%d,%d,%d,%d,%d,%d,%d,%d latch=%02X chrGD=%d\n",
          Doctor::modeGD, Doctor::mirroring, Doctor::chrModeTGD, Doctor::prgModeTGD,
          Doctor::prgMC[0], Doctor::prgMC[1], Doctor::prgMC[2], Doctor::prgMC[3],
          Doctor::chrTGD[0], Doctor::chrTGD[1], Doctor::chrTGD[2], Doctor::chrTGD[3],
          Doctor::chrTGD[4], Doctor::chrTGD[5], Doctor::chrTGD[6], Doctor::chrTGD[7],
          Doctor::latchGD, Doctor::chrGD);
}

static std::vector<uint8_t> dumpBuf;
static void dumpSection(const char* name, const uint8_t* data, size_t len) {
  char hdr[64]; int n = snprintf(hdr, sizeof(hdr), "\n== %s %zu bytes ==\n", name, len);
  dumpBuf.insert(dumpBuf.end(), hdr, hdr + n);
  dumpBuf.insert(dumpBuf.end(), data, data + len);
}
int gd_dump_build() {
  dumpBuf.clear();
  if (!machineReady) return 0;
  auto* cpu = CPU::CPU[0]; auto* ppu = PPU::PPU[0];
  char info[1024];
  int n = snprintf(info, sizeof(info),
    "gdconv memory dump\nframe=%u pc=%04X A=%02X X=%02X Y=%02X SP=%02X P=%02X cycles=%llu\n"
    "PPU ctrl=%02X mask=%02X status=%02X VRAMAddr=%04X\n"
    "Doctor mode=%d mirror=%d chrMode=%d prgTGD=%d latch=%02X chrGD=%d\n"
    "prgMC=%d,%d,%d,%d chrTGD=%d,%d,%d,%d,%d,%d,%d,%d\n",
    GFX::frameCount, cpu->PC, cpu->A, cpu->X, cpu->Y, cpu->SP, cpu->P,
    (unsigned long long)cpu->CycleCount,
    ppu->Reg2000, ppu->Reg2001, ppu->Reg2002, (unsigned)ppu->VRAMAddr,
    Doctor::modeGD, Doctor::mirroring, Doctor::chrModeTGD, Doctor::prgModeTGD,
    Doctor::latchGD, Doctor::chrGD,
    Doctor::prgMC[0], Doctor::prgMC[1], Doctor::prgMC[2], Doctor::prgMC[3],
    Doctor::chrTGD[0], Doctor::chrTGD[1], Doctor::chrTGD[2], Doctor::chrTGD[3],
    Doctor::chrTGD[4], Doctor::chrTGD[5], Doctor::chrTGD[6], Doctor::chrTGD[7]);
  dumpBuf.insert(dumpBuf.end(), info, info + n);
  dumpSection("CPU_RAM", cpu->RAM, cpu->RAMSize > 0 ? cpu->RAMSize : 2048);
  dumpSection("WRAM", Doctor::wram, sizeof(Doctor::wram));
  dumpSection("PRGRAM", Doctor::prgram, sizeof(Doctor::prgram));
  dumpSection("CHRRAM", Doctor::chrram, sizeof(Doctor::chrram));
  dumpSection("VRAM_NT", &ppu->VRAM[0][0], 4 * 1024);
  dumpSection("OAM", ppu->Sprite, 256);
  dumpSection("PALETTE", ppu->Palette, 32);
  dumpSection("FRAMEBUFFER_RGBA", rgba, sizeof(rgba));
  return (int)dumpBuf.size();
}
const uint8_t* gd_dump_data() { return dumpBuf.data(); }
int gd_peek_cpu(int addr) {
  if (!machineReady) return 0;
  int bank = (addr >> 12) & 0xF;
  return CPU::CPU[0]->ReadHandlerDebug[bank](bank, addr & 0xFFF) & 0xFF;
}
} // extern "C"
