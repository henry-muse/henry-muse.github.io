// Extra .nes mappers for emu, on top of jsnes (Apache-2.0, see
// LICENSE-jsnes).  jsnes itself covers mappers
// 0/1/2/3/4/5/7/9/11/34/38/66/71/79/94/118/119/140/180/240/241.
// This file adds the common licensed-game mappers jsnes lacks, as
// subclasses of jsnes's Mapper0.  Expansion audio (VRC6/VRC7/N163/FME-7
// sound) is not reproduced; those games run without that sound.
// IRQ counters are scanline-approximated where the real chip counts
// CPU cycles.  Written for VintageGadgetHK's emu page.
(function (global) {
  "use strict";

  function makeExtraMappers(Mapper0) {
    // Base with banking helpers.  jsnes counts PRG in 16 KB banks
    // (rom.romCount) and CHR in 4 KB banks (rom.vromCount).
    class Base extends Mapper0 {
      prg8(slot, bank) { this.load8kRomBank(bank, 0x8000 + slot * 0x2000); }
      prg16(slot, bank) { this.loadRomBank(bank, 0x8000 + slot * 0x4000); }
      prg32(bank) { this.load32kRomBank(bank, 0x8000); }
      chr1(slot, bank) { this.load1kVromBank(bank, slot * 0x400); }
      chr2(slot, bank) { this.load2kVromBank(bank, slot * 0x800); }
      chr4(slot, bank) { this.loadVromBank(bank, slot * 0x1000); }
      chr8(bank) { this.load8kVromBank(bank * 2, 0); }
      lastPrg8() { return this.nes.rom.romCount * 2 - 1; }
      lastPrg16() { return this.nes.rom.romCount - 1; }
      mirror(kind) {
        const r = this.nes.rom;
        this.nes.ppu.setMirroring(
          kind === "h" ? r.HORIZONTAL_MIRRORING :
          kind === "v" ? r.VERTICAL_MIRRORING :
          kind === "1" ? r.SINGLESCREEN_MIRRORING2 :
          r.SINGLESCREEN_MIRRORING);
      }
      // Default power-on layout: first PRG bank(s) switchable, last fixed.
      initPrg16() { this.prg16(0, 0); this.prg16(1, this.lastPrg16()); }
      initPrg8(fixedLast) {
        const n = fixedLast === undefined ? 1 : fixedLast;
        for (let i = 0; i < 4; i++)
          this.prg8(i, i >= 4 - n ? this.lastPrg8() - (3 - i) : i);
      }
      loadROM() {
        if (!this.nes.rom.valid) throw new Error("Invalid ROM");
        this.init();
        this.loadCHRROM();
        this.loadBatteryRam();
        this.nes.cpu.requestIrq(this.nes.cpu.IRQ_RESET);
      }
      init() { this.initPrg16(); }
      write(address, value) {
        if (address < 0x8000) { this.writeLow(address, value); return; }
        this.reg(address, value & 0xff);
      }
      writeLow(address, value) { this.superWrite(address, value); }
      superWrite(address, value) { Mapper0.prototype.write.call(this, address, value); }
      reg() {}
      // CPU-cycle IRQ counter, clocked approximately per scanline.
      irqTick(cycles) {
        if (!this.irqEnabled) return;
        this.irqCounter -= cycles === undefined ? 114 : cycles;
        if (this.irqCounter <= 0) {
          this.irqCounter += this.irqReload ? this.irqReload : 0x10000;
          this.nes.cpu.requestIrq(this.nes.cpu.IRQ_NORMAL);
        }
      }
      clockIrqCounter() { this.irqTick(114); }
    }

    const M = {};
    const def = (nums, cls) => { for (const n of nums) M[n] = cls; };

    // 10: MMC4 (Fire Emblem) - like MMC2 but 16 KB PRG.
    def([10], class extends Base {
      init() {
        this.initPrg16();
        this.fd = [0, 0]; this.fe = [0, 0]; this.latch = [0xfe, 0xfe];
      }
      upd(i) { this.chr4(i, this.latch[i] === 0xfd ? this.fd[i] : this.fe[i]); }
      reg(a, v) {
        switch (a & 0xf000) {
          case 0xa000: this.prg16(0, v & 0x0f); break;
          case 0xb000: this.fd[0] = v & 0x1f; this.upd(0); break;
          case 0xc000: this.fe[0] = v & 0x1f; this.upd(0); break;
          case 0xd000: this.fd[1] = v & 0x1f; this.upd(1); break;
          case 0xe000: this.fe[1] = v & 0x1f; this.upd(1); break;
          case 0xf000: this.mirror(v & 1 ? "h" : "v"); break;
        }
      }
      latchAccess(a) {
        const set = (i, s) => { if (this.latch[i] !== s) { this.latch[i] = s; this.upd(i); } };
        if (a === 0x0fd8) set(0, 0xfd);
        else if (a === 0x0fe8) set(0, 0xfe);
        else if (a >= 0x1fd8 && a <= 0x1fdf) set(1, 0xfd);
        else if (a >= 0x1fe8 && a <= 0x1fef) set(1, 0xfe);
      }
    });

    // 16: Bandai FCG - CHR 1 KB x8, PRG 16 KB, mirroring, IRQ.
    def([16], class extends Base {
      init() { this.initPrg16(); this.irqEnabled = false; this.irqCounter = 0; this.irqReload = 0; }
      writeLow(a, v) {
        if (a < 0x6000) { this.superWrite(a, v); return; }
        if (a < 0x8000) { this.superWrite(a, v); return; }
      }
      reg(a, v) {
        if (a <= 0x87ff) this.chr1(a & 7, v);
        else if (a <= 0x8fff) {
          switch (a & 0x0f00) {
            case 0x0800: this.mirror(["v", "h", "0", "1"][v & 3]); break;
            case 0x0900: break; // EEPROM, not reproduced
            case 0x0a00:
              this.irqEnabled = !!(v & 1);
              if (this.irqEnabled) this.irqCounter = this.irqReload;
              break;
            case 0x0b00: this.irqReload = (this.irqReload & 0xff00) | v; break;
            case 0x0c00: this.irqReload = (this.irqReload & 0x00ff) | (v << 8); break;
            case 0x0d00: break;
            case 0x0e00: break;
            case 0x0f00: this.prg16(0, v & 0x0f); break;
          }
        }
      }
    });

    // 18: Jaleco SS88006 - PRG 8 KB x4, CHR 1 KB x8, mirroring, IRQ.
    def([18], class extends Base {
      init() {
        this.initPrg8(0);
        this.regs = new Array(16).fill(0);
        this.irqEnabled = false; this.irqCounter = 0; this.irqReload = 0;
      }
      reg(a, v) {
        const r = (a >> 12) & 0x0f;
        if (a & 1) this.regs[r] = (this.regs[r] & 0x0f) | (v << 4);
        else this.regs[r] = (this.regs[r] & 0xf0) | (v & 0x0f);
        const val = this.regs[r];
        if (r < 8) this.chr1(r, val);
        else if (r < 12) this.prg8(r - 8, val);
        else if (r === 12) this.mirror(["h", "v", "0", "1"][val & 3]);
        else if (r === 13) {
          this.irqReload = val | (this.regs[14] << 8);
          this.irqCounter = this.irqReload;
          this.irqEnabled = !!(val & 0x0f) || true;
        } else if (r === 14) {
          this.irqReload = this.regs[13] | (val << 8);
          this.irqCounter = this.irqReload;
        } else if (r === 15) {
          this.irqEnabled = !!(val & 1);
          if (this.irqEnabled) this.irqCounter = this.irqReload;
        }
      }
    });

    // 19: Namco 163 - PRG 8 KB, CHR 1 KB (with NT-from-CHR), IRQ.
    // Expansion sound not reproduced.
    def([19], class extends Base {
      init() {
        this.initPrg8(1);
        this.irqEnabled = false; this.irqCounter = 0; this.irqReload = 0;
      }
      writeLow(a, v) {
        if (a >= 0x4800 && a < 0x5000) return; // sound RAM
        if (a >= 0x5000 && a < 0x5800) {
          this.irqReload = (this.irqReload & 0xff00) | v;
          this.irqCounter = this.irqReload; return;
        }
        if (a >= 0x5800 && a < 0x6000) {
          this.irqReload = (this.irqReload & 0x00ff) | ((v & 0x7f) << 8);
          this.irqEnabled = !!(v & 0x80);
          this.irqCounter = this.irqReload; return;
        }
        this.superWrite(a, v);
      }
      reg(a, v) {
        if (a < 0xc000) { // CHR 1 KB; banks $E0-$FF select CIRAM NT
          const slot = (a - 0x8000) >> 11;
          if (v >= 0xe0) {
            // Approximate: leave mirroring to the NT slots chosen.
            if (slot >= 8) this.mirror(v & 1 ? "1" : "0");
          } else this.chr1(slot, v);
        } else if (a < 0xf800) {
          this.prg8((a - 0xe000) >> 11, v & 0x3f);
        }
      }
      clockIrqCounter() {
        if (!this.irqEnabled) return;
        this.irqCounter += 114;
        if (this.irqCounter >= 0x8000) {
          this.irqCounter = this.irqReload;
          this.nes.cpu.requestIrq(this.nes.cpu.IRQ_NORMAL);
        }
      }
    });

    // VRC IRQ helper (shared shape for 21/23/25/24/26/73/85).
    class VrcBase extends Base {
      vrcIrqInit() {
        this.irqLatch = 0; this.irqCounter = 0;
        this.irqEnabled = false; this.irqEnableAfter = false; this.irqScanline = false;
        this.irqPrescaler = 0;
      }
      vrcIrqReg(which, v) {
        if (which === 0) this.irqLatch = (this.irqLatch & 0xf0) | (v & 0x0f);
        else if (which === 1) this.irqLatch = (this.irqLatch & 0x0f) | (v << 4);
        else if (which === 2) {
          this.irqScanline = !!(v & 4);
          this.irqEnableAfter = !!(v & 2);
          this.irqEnabled = !!(v & 1);
          if (this.irqEnabled) { this.irqCounter = this.irqLatch; this.irqPrescaler = 0; }
        } else {
          this.irqEnabled = this.irqEnableAfter;
        }
      }
      clockIrqCounter() {
        if (!this.irqEnabled) return;
        let ticks;
        if (this.irqScanline) ticks = 1;
        else {
          this.irqPrescaler += 341;
          ticks = Math.floor(this.irqPrescaler / 3);
          this.irqPrescaler %= 3;
          // prescaler counts dots; convert: one tick per 114 CPU cycles
          ticks = 1;
        }
        for (let i = 0; i < ticks; i++) {
          if (this.irqCounter === 0xff) {
            this.irqCounter = this.irqLatch;
            this.nes.cpu.requestIrq(this.nes.cpu.IRQ_NORMAL);
          } else this.irqCounter++;
        }
      }
    }

    // 21/23/25: VRC4 / VRC2.  Address-line variants are approximated by
    // using the low address bits, which covers the common wirings.
    def([21, 23, 25], class extends VrcBase {
      init() {
        this.prg8(0, 0); this.prg8(1, 1);
        this.prg8(2, this.lastPrg8() - 1); this.prg8(3, this.lastPrg8());
        this.chrRegs = new Array(8).fill(0);
        this.vrcIrqInit();
      }
      reg(a, v) {
        const hi = a & 0xf000, lo = a & 0x0f;
        if (hi === 0x8000) this.prg8(0, v & 0x1f);
        else if (hi === 0xa000) this.prg8(1, v & 0x1f);
        else if (hi === 0x9000) {
          if (lo < 4) this.mirror(["v", "h", "0", "1"][v & 3]);
          else if (lo < 8) { /* PRG mode swap, approximated */ }
          else this.vrcIrqReg(lo - 8 > 3 ? 3 : lo - 8, v);
        } else if (hi >= 0xb000 && hi <= 0xe000) {
          const slot = ((hi - 0xb000) >> 12) * 2 + (lo >= 2 ? 1 : 0);
          if (lo & 1) this.chrRegs[slot] = (this.chrRegs[slot] & 0x0f) | (v << 4);
          else this.chrRegs[slot] = (this.chrRegs[slot] & 0xf0) | (v & 0x0f);
          this.chr1(slot, this.chrRegs[slot] >> (this.nes.rom.mapperType === 22 ? 1 : 0));
        } else if (hi === 0xf000) {
          this.vrcIrqReg(lo > 3 ? 3 : lo, v);
        }
      }
    });
    // 22: VRC2a (CHR banks shifted) - same class, handled above via
    // mapperType check; register it too.
    M[22] = M[23];

    // 24/26: VRC6 - PRG 16 KB + 8 KB, CHR 1 KB, mirroring, IRQ.
    def([24, 26], class extends VrcBase {
      init() {
        this.prg16(0, 0);
        this.prg8(2, 0); this.prg8(3, this.lastPrg8());
        this.vrcIrqInit();
      }
      reg(a, v) {
        const hi = a & 0xf000, lo = a & 0x03;
        if (hi === 0x8000) this.prg16(0, v & 0x0f);
        else if (hi === 0xc000) this.prg8(2, v & 0x1f);
        else if (hi === 0xb000) { /* sound */ }
        else if (hi === 0xd000 || hi === 0xe000) {
          const slot = ((hi - 0xd000) >> 12) * 4 + lo;
          this.chr1(slot, v);
        } else if (hi === 0xf000) {
          if (lo === 0) {
            const m = v & 3;
            this.mirror(m === 0 ? "v" : m === 1 ? "h" : m === 2 ? "0" : "1");
          } else this.vrcIrqReg(lo - 1 > 2 ? 3 : lo, v);
        }
      }
    });

    // 32: Irem G-101 - PRG 8 KB, CHR 1/2 KB modes, mirroring.
    def([32], class extends Base {
      init() {
        this.prg8(0, 0); this.prg8(1, 1);
        this.prg8(2, this.lastPrg8() - 1); this.prg8(3, this.lastPrg8());
        this.chrMode = 0; this.chrRegs = new Array(8).fill(0);
      }
      updChr() {
        if (this.chrMode) for (let i = 0; i < 8; i++) this.chr1(i, this.chrRegs[i]);
        else for (let i = 0; i < 4; i++) this.chr2(i, this.chrRegs[i * 2] >> 1);
      }
      reg(a, v) {
        if (a >= 0x8000 && a <= 0x8fff) { this.chrRegs[a & 7] = v; this.updChr(); }
        else if (a >= 0x9000 && a <= 0x9fff) {
          this.mirror(v & 1 ? "h" : "v");
          this.chrMode = (v >> 1) & 1; this.updChr();
        } else if (a >= 0xa000 && a <= 0xafff) { this.prg8(0, (v & 0x1f) - 1); this.prg8(1, v & 0x1f); }
        else if (a >= 0xb000 && a <= 0xbfff) this.prg8(0, v & 0x1f);
      }
    });

    // 33/48: Taito TC0190/TC0690 - PRG 8 KB, CHR 2/1 KB, mirroring (+IRQ on 48).
    def([33, 48], class extends Base {
      init() {
        this.prg8(0, 0); this.prg8(1, 1);
        this.prg8(2, this.lastPrg8() - 1); this.prg8(3, this.lastPrg8());
        this.irqEnabled = false; this.irqCounter = 0; this.irqReload = 0;
      }
      reg(a, v) {
        switch (a & 0xe003) {
          case 0x8000: this.prg8(0, v & 0x3f); break;
          case 0x8001: this.prg8(1, v & 0x3f); break;
          case 0x8002: this.chr2(0, v >> 1); break;
          case 0x8003: this.chr2(1, v >> 1); break;
          case 0xa000: this.chr1(4, v); break;
          case 0xa001: this.chr1(5, v); break;
          case 0xa002: this.chr1(6, v); break;
          case 0xa003: this.chr1(7, v); break;
          case 0xc000: this.mirror(v & 0x40 ? "h" : "v"); break;
          case 0xc002: this.irqReload = v; this.irqCounter = v; break;
          case 0xc003: this.irqEnabled = !!(v & 1); break;
        }
      }
      clockIrqCounter() {
        if (!this.irqEnabled) return;
        if (this.irqCounter === 0) {
          this.irqCounter = this.irqReload;
          this.nes.cpu.requestIrq(this.nes.cpu.IRQ_NORMAL);
        } else this.irqCounter--;
      }
    });

    // 64: Tengen RAMBO-1 - MMC3-like with 1 KB CHR mode + scanline IRQ.
    def([64], class extends Base {
      init() {
        this.prgMode = 0; this.chrMode = 0; this.select = 0;
        this.regs = new Array(16).fill(0);
        this.irqLatch = 0; this.irqCounter = 0; this.irqEnabled = false; this.irqReload = false;
        this.upd();
      }
      upd() {
        const r = this.regs, last = this.lastPrg8();
        if (this.prgMode) {
          this.prg8(0, last - 1); this.prg8(1, r[7]); this.prg8(2, r[6]); this.prg8(3, last);
        } else {
          this.prg8(0, r[6]); this.prg8(1, r[7]); this.prg8(2, last - 1); this.prg8(3, last);
        }
        if (this.chrMode) {
          for (let i = 0; i < 8; i++) this.chr1(i, r[i]);
        } else {
          this.chr2(0, r[0] >> 1); this.chr2(1, r[1] >> 1);
          for (let i = 0; i < 4; i++) this.chr1(4 + i, r[2 + i]);
        }
      }
      reg(a, v) {
        const even = !(a & 1);
        if (a < 0xa000) {
          if (even) {
            this.select = v & 0x0f;
            this.prgMode = (v >> 6) & 1;
            this.chrMode = (v >> 7) & 1;
            this.upd();
          } else { this.regs[this.select] = v; this.upd(); }
        } else if (a < 0xc000) {
          if (even) this.mirror(v & 1 ? "h" : "v");
        } else if (a < 0xe000) {
          if (even) this.irqLatch = v;
          else this.irqReload = true;
        } else {
          this.irqEnabled = !even;
          if (even) this.nes.cpu.requestIrq(this.nes.cpu.IRQ_NORMAL) /* ack approx */;
        }
      }
      clockIrqCounter() {
        if (this.irqCounter === 0 || this.irqReload) {
          this.irqCounter = this.irqLatch;
          this.irqReload = false;
        } else this.irqCounter--;
        if (this.irqCounter === 0 && this.irqEnabled)
          this.nes.cpu.requestIrq(this.nes.cpu.IRQ_NORMAL);
      }
    });

    // 65: Irem H3001 - PRG 8 KB, CHR 1 KB, mirroring, IRQ.
    def([65], class extends Base {
      init() {
        this.prg8(0, 0); this.prg8(1, 1); this.prg8(2, 2);
        this.prg8(3, this.lastPrg8());
        this.irqEnabled = false; this.irqCounter = 0; this.irqReload = 0;
      }
      reg(a, v) {
        if (a >= 0x8000 && a <= 0x87ff) this.prg8(1, v & 0x1f);
        else if (a >= 0x9000 && a <= 0x97ff) {
          this.irqEnabled = !!(v & 0x80);
          if (this.irqEnabled) this.irqCounter = this.irqReload;
        } else if (a >= 0x9800 && a <= 0x9fff) this.irqReload = (this.irqReload & 0xff00) | v;
        else if (a >= 0xa000 && a <= 0xa7ff) this.irqReload = (this.irqReload & 0x00ff) | (v << 8);
        else if (a >= 0xb000 && a <= 0xb7ff) this.chr1(0, v);
        else if (a >= 0xb800 && a <= 0xbfff) this.chr1(1, v);
        else if (a >= 0xc000 && a <= 0xc7ff) this.chr1(2, v);
        else if (a >= 0xc800 && a <= 0xcfff) this.chr1(3, v);
        else if (a >= 0xd000 && a <= 0xd7ff) this.chr1(4, v);
        else if (a >= 0xd800 && a <= 0xdfff) this.chr1(5, v);
        else if (a >= 0xe000 && a <= 0xe7ff) this.chr1(6, v);
        else if (a >= 0xe800 && a <= 0xefff) this.chr1(7, v);
        else if (a >= 0xf000 && a <= 0xf7ff) this.prg8(0, v & 0x1f);
        else if (a >= 0xf800) this.mirror(v & 1 ? "h" : "v");
      }
    });

    // 67: Sunsoft-3 - PRG 16 KB, CHR 2 KB, mirroring, IRQ.
    def([67], class extends Base {
      init() {
        this.initPrg16();
        this.irqEnabled = false; this.irqCounter = 0; this.irqReload = 0;
      }
      reg(a, v) {
        if (a < 0x9000) this.chr2((a >> 11) & 3, v & 0x1f);
        else if (a < 0xa000) this.mirror(["v", "h", "0", "1"][v & 3]);
        else if (a < 0xb000) {
          this.irqEnabled = !!(v & 0x10);
          if (this.irqEnabled) this.irqCounter = this.irqReload;
        } else if (a < 0xc000) this.irqReload = (this.irqReload & 0x00ff) | (v << 8);
        else if (a < 0xd000) this.irqReload = (this.irqReload & 0xff00) | v;
        else if (a >= 0xe000) this.prg16(0, v & 0x0f);
      }
    });

    // 68: Sunsoft-4 - PRG 16 KB, CHR 2 KB, NT control approximated.
    def([68], class extends Base {
      init() { this.initPrg16(); }
      reg(a, v) {
        if (a < 0x9000) this.chr2((a >> 11) & 3, v & 0x3f);
        else if (a >= 0xc000 && a < 0xe000) {
          if (v & 0x10) this.mirror(v & 3 ? "1" : "0");
          else this.mirror(v & 1 ? "h" : "v");
        } else if (a >= 0xf000) this.prg16(0, v & 0x0f);
      }
    });

    // 69: Sunsoft FME-7 - PRG 8 KB, CHR 1 KB, mirroring, IRQ.
    def([69], class extends Base {
      init() {
        this.prg8(0, 0); this.prg8(1, 1); this.prg8(2, 2);
        this.prg8(3, this.lastPrg8());
        this.cmd = 0;
        this.irqEnabled = false; this.irqCounter = 0; this.irqReload = 0;
      }
      reg(a, v) {
        if (a < 0xa000) { this.cmd = v & 0x0f; return; }
        if (a >= 0xc000) return;
        const c = this.cmd;
        if (c < 8) this.chr1(c, v);
        else if (c === 8) { if (!(v & 0x40)) this.prg8(0, v & 0x3f); }
        else if (c === 9) this.prg8(1, v & 0x3f);
        else if (c === 10) this.prg8(2, v & 0x3f);
        else if (c === 11) this.prg8(3, v & 0x3f);
        else if (c === 12) this.mirror(["v", "h", "0", "1"][v & 3]);
        else if (c === 13) {
          this.irqEnabled = !!(v & 0x81) && !!(v & 1);
          if (this.irqEnabled) this.irqCounter = this.irqReload;
        } else if (c === 14) this.irqReload = (this.irqReload & 0xff00) | v;
        else if (c === 15) this.irqReload = (this.irqReload & 0x00ff) | (v << 8);
      }
    });

    // 70/152: Bandai - PRG 16 KB, CHR 8 KB (152: 1-screen mirroring).
    def([70, 152], class extends Base {
      init() { this.initPrg16(); }
      reg(a, v) {
        this.prg16(0, (v >> 4) & 0x0f);
        this.chr8(v & 0x0f);
        if (this.nes.rom.mapperType === 152) this.mirror(v & 0x80 ? "1" : "0");
      }
    });

    // 72/92: Jaleco JF-17/JF-19 - latch PRG 16 KB / CHR 8 KB.
    def([72, 92], class extends Base {
      init() { this.initPrg16(); this.prgBank = 0; this.chrBank = 0; }
      reg(a, v) {
        if (v & 0x80) this.prg16(0, v & 0x0f);
        if (v & 0x40) this.chr8(v & 0x0f);
      }
    });

    // 73: Konami VRC3 - PRG 16 KB, IRQ counter.
    def([73], class extends VrcBase {
      init() { this.initPrg16(); this.vrcIrqInit(); this.irqLatch16 = 0; }
      reg(a, v) {
        if (a >= 0x8000 && a <= 0x8fff) this.irqLatch16 = (this.irqLatch16 & 0xfff0) | (v & 0x0f);
        else if (a >= 0x9000 && a <= 0x9fff) this.irqLatch16 = (this.irqLatch16 & 0xff0f) | ((v & 0x0f) << 4);
        else if (a >= 0xa000 && a <= 0xafff) this.irqLatch16 = (this.irqLatch16 & 0xf0ff) | ((v & 0x0f) << 8);
        else if (a >= 0xb000 && a <= 0xbfff) this.irqLatch16 = (this.irqLatch16 & 0x0fff) | ((v & 0x0f) << 12);
        else if (a >= 0xc000 && a <= 0xcfff) {
          this.irqEnabled = !!(v & 2);
          this.irqEnableAfter = !!(v & 1);
          if (this.irqEnabled) this.irqCounter16 = this.irqLatch16;
        } else if (a >= 0xd000 && a <= 0xdfff) this.irqEnabled = this.irqEnableAfter;
        else if (a >= 0xf000) this.prg16(0, v & 0x07);
      }
      clockIrqCounter() {
        if (!this.irqEnabled) return;
        this.irqCounter16 = (this.irqCounter16 || 0) + 114;
        if (this.irqCounter16 >= 0x10000) {
          this.irqCounter16 = this.irqLatch16;
          this.nes.cpu.requestIrq(this.nes.cpu.IRQ_NORMAL);
        }
      }
    });

    // 75: Konami VRC1 - PRG 8 KB, CHR 4 KB, mirroring.
    def([75], class extends Base {
      init() {
        this.prg8(0, 0); this.prg8(1, 1); this.prg8(2, 2);
        this.prg8(3, this.lastPrg8());
        this.chrRegs = [0, 0];
      }
      reg(a, v) {
        if (a >= 0x8000 && a <= 0x8fff) this.prg8(0, v & 0x0f);
        else if (a >= 0x9000 && a <= 0x9fff) {
          this.mirror(v & 0x10 ? "h" : "v");
          this.chrRegs[0] = (this.chrRegs[0] & 0x0f) | ((v & 0x0f) << 4);
          this.chr4(0, this.chrRegs[0] >> 1);
        } else if (a >= 0xa000 && a <= 0xafff) this.prg8(1, v & 0x0f);
        else if (a >= 0xb000 && a <= 0xbfff) {
          this.chrRegs[0] = (this.chrRegs[0] & 0xf0) | (v & 0x0f);
          this.chr4(0, this.chrRegs[0] >> 1);
        } else if (a >= 0xc000 && a <= 0xcfff) this.prg8(2, v & 0x0f);
        else if (a >= 0xe000 && a <= 0xefff) {
          this.chrRegs[1] = (this.chrRegs[1] & 0xf0) | (v & 0x0f);
          this.chr4(1, this.chrRegs[1] >> 1);
        } else if (a >= 0xf000) {
          this.chrRegs[1] = (this.chrRegs[1] & 0x0f) | ((v & 0x0f) << 4);
          this.chr4(1, this.chrRegs[1] >> 1);
        }
      }
    });

    // 76: Namco 109 - PRG 8 KB x2 fixed last two, CHR 2 KB.
    def([76], class extends Base {
      init() {
        this.prg8(0, 0); this.prg8(1, 1);
        this.prg8(2, this.lastPrg8() - 1); this.prg8(3, this.lastPrg8());
      }
      reg(a, v) {
        if (a >= 0x8000 && a <= 0x8fff) this.chr2(0, v & 0x1f);
        else if (a >= 0x9000 && a <= 0x9fff) this.chr2(1, v & 0x1f);
        else if (a >= 0xa000 && a <= 0xafff) this.chr2(2, v & 0x1f);
        else if (a >= 0xb000 && a <= 0xbfff) this.chr2(3, v & 0x1f);
        else if (a >= 0xc000 && a <= 0xcfff) this.prg8(0, v & 0x1f);
        else if (a >= 0xe000 && a <= 0xefff) this.prg8(1, v & 0x1f);
      }
    });

    // 78: Irem 74HC161/32 - PRG 16 KB, CHR 8 KB, mirroring bit.
    def([78], class extends Base {
      init() { this.initPrg16(); }
      reg(a, v) {
        this.prg16(0, (v >> 4) & 0x07);
        this.chr8(v & 0x0f);
        this.mirror(v & 0x08 ? "h" : "v");
      }
    });

    // 80/82/95/154/206/210: Namco/Taito 8 KB PRG + 1/2 KB CHR family.
    def([80, 82, 95, 154, 206, 210], class extends Base {
      init() {
        this.prg8(0, 0); this.prg8(1, 1);
        this.prg8(2, this.lastPrg8() - 1); this.prg8(3, this.lastPrg8());
      }
      reg(a, v) {
        const m = this.nes.rom.mapperType;
        if (a >= 0x7ef0 && a <= 0x7eff) { /* handled in writeLow */ }
        if (a >= 0x8000 && a <= 0x8fff) this.chr2(0, v & 0x3f);
        else if (a >= 0x9000 && a <= 0x9fff) this.chr2(1, v & 0x3f);
        else if (a >= 0xa000 && a <= 0xafff) {
          if (m === 95 || m === 154) this.chr1(4, v);
          else this.chr1(4, v);
        } else if (a >= 0xb000 && a <= 0xbfff) this.chr1(5, v);
        else if (a >= 0xc000 && a <= 0xcfff) this.chr1(6, v);
        else if (a >= 0xd000 && a <= 0xdfff) this.chr1(7, v);
        else if (a >= 0xe000 && a <= 0xefff) this.prg8(0, v & 0x1f);
        else if (a >= 0xf000) {
          this.prg8(1, v & 0x1f);
          if (m === 95) this.mirror(v & 0x20 ? "1" : "0");
          if (m === 154) this.mirror(v & 0x40 ? "h" : "v");
          if (m === 210) this.mirror(v & 0x80 ? "h" : "v");
        }
      }
      writeLow(a, v) {
        if (a >= 0x7ef0 && a <= 0x7eff) {
          const m = this.nes.rom.mapperType;
          if (m === 80 || m === 82 || m === 210) {
            const r = a & 0x0f;
            if (r < 8) this.chr1(r, v);
            else if (r === 8) this.prg8(0, v & 0x1f);
            else if (r === 9) this.prg8(1, v & 0x1f);
            else if (r === 10) this.mirror(v & 1 ? "h" : "v");
            return;
          }
        }
        this.superWrite(a, v);
      }
    });

    // 85: Konami VRC7 - PRG 8 KB, CHR 1 KB, mirroring, IRQ (no FM sound).
    def([85], class extends VrcBase {
      init() {
        this.prg8(0, 0); this.prg8(1, 1); this.prg8(2, 2);
        this.prg8(3, this.lastPrg8());
        this.vrcIrqInit();
      }
      reg(a, v) {
        if (a >= 0x8000 && a <= 0x8fff) this.prg8(0, v & 0x3f);
        else if (a >= 0x9000 && a <= 0x9fff) this.prg8(1, v & 0x3f);
        else if (a >= 0xa000 && a <= 0xafff) this.prg8(2, v & 0x3f);
        else if (a >= 0xb000 && a <= 0xefff) {
          const slot = ((a - 0xb000) >> 12) * 2 + ((a >> 3) & 1);
          this.chr1(slot, v);
        } else if (a >= 0xf000) {
          if ((a & 0x0f) === 0) this.mirror(v & 1 ? "h" : "v");
          else this.vrcIrqReg((a & 0x0f) - 1 > 2 ? 3 : (a & 0x0f) - 1, v);
        }
      }
    });

    // 87: Jaleco - CHR 8 KB only.
    def([87], class extends Base {
      init() { this.prg32(0); }
      reg(a, v) { this.chr8(((v & 1) << 1) | ((v >> 1) & 1)); }
    });

    // 88: Namco 118 - PRG 16 KB fixed last, CHR 2/1 KB.
    def([88], class extends Base {
      init() { this.initPrg16(); }
      reg(a, v) {
        if (a >= 0x8000 && a <= 0x8fff) this.chr2(0, v & 0x3f);
        else if (a >= 0x9000 && a <= 0x9fff) this.chr2(1, v & 0x3f);
        else if (a >= 0xa000 && a <= 0xafff) this.chr1(4, v);
        else if (a >= 0xb000 && a <= 0xbfff) this.chr1(5, v);
        else if (a >= 0xc000 && a <= 0xcfff) this.chr1(6, v);
        else if (a >= 0xd000 && a <= 0xdfff) this.chr1(7, v);
        else if (a >= 0xe000 && a <= 0xefff) this.prg16(0, v & 0x0f);
      }
    });

    // 89/93: Sunsoft-2 - PRG 16 KB, CHR 8 KB (89: 1-screen bit).
    def([89, 93], class extends Base {
      init() { this.initPrg16(); }
      reg(a, v) {
        this.prg16(0, (v >> 4) & 0x07);
        this.chr8(v & 0x0f);
        if (this.nes.rom.mapperType === 89) this.mirror(v & 0x08 ? "1" : "0");
      }
    });

    // 97: Irem TAM-S1 - PRG 32 KB, CHR 8 KB, 1-screen.
    def([97], class extends Base {
      init() { this.prg32(0); }
      reg(a, v) {
        this.prg32((v >> 4) & 1);
        this.chr8(v & 0x03);
        this.mirror(v & 0x80 ? "1" : "0");
      }
    });

    // 113: Sachen 74LS374 - PRG 32 KB, CHR 8 KB, mirroring.
    def([113], class extends Base {
      init() { this.prg32(0); }
      reg(a, v) {
        this.prg32((v >> 3) & 0x07);
        this.chr8(v & 0x07);
        this.mirror(v & 0x80 ? "h" : "v");
      }
    });

    // 185: CNROM with protection - CHR bank only when bits match.
    def([185], class extends Base {
      init() { this.prg32(0); }
      reg(a, v) {
        if ((v & 0x0d) === 0x00) this.chr8((v >> 4) & 0x03);
      }
    });

    // 193: NTDEC - PRG 16 KB, CHR 8 KB.
    def([193], class extends Base {
      init() { this.initPrg16(); }
      reg(a, v) {
        this.prg16(0, (v >> 4) & 0x0f);
        this.chr8(v & 0x0f);
      }
    });

    return M;
  }

  // Load a .nes into a jsnes NES instance, using an extra mapper when
  // jsnes does not support the ROM's mapper.  Returns the mapper number.
  // Throws if the mapper is unsupported by both.
  function loadNES(nes, bytes) {
    if (bytes.length < 16 || bytes[0] !== 0x4e || bytes[1] !== 0x45 ||
        bytes[2] !== 0x53 || bytes[3] !== 0x1a)
      throw new Error("唔係 .nes 檔");
    const mapper = (bytes[6] >> 4) | (bytes[7] & 0xf0);
    const toStr = (b) => {
      let s = "";
      for (let i = 0; i < b.length; i += 0x8000)
        s += String.fromCharCode.apply(null, b.subarray(i, i + 0x8000));
      return s;
    };
    try {
      nes.loadROM(toStr(bytes));
      return mapper;
    } catch (e) {
      if (!/Unsupported mapper/.test(String(e && e.message))) throw e;
    }
    // Extra mapper: load as mapper 0 to build the ROM object, then swap
    // in our mapper class (subclass of jsnes's Mapper0) and reload.
    const patched = new Uint8Array(bytes);
    patched[6] &= 0x0f;
    patched[7] &= 0x0f;
    nes.loadROM(toStr(patched));
    const Mapper0 = nes.mmap.constructor;
    const extra = makeExtraMappers(Mapper0);
    const Cls = extra[mapper];
    if (!Cls) throw new Error("mapper " + mapper + " 未支援");
    nes.rom.mapperType = mapper;
    nes.mmap = new Cls(nes);
    nes.mmap.loadROM();
    nes.cpu._updateCartridgeLoader();
    nes.ppu.setMirroring(nes.rom.getMirroringType());
    if (nes.mmap.initMirroring) nes.mmap.initMirroring();
    return mapper;
  }

  global.emuExtraMappers = { loadNES, makeExtraMappers };
})(typeof window !== "undefined" ? window : globalThis);
