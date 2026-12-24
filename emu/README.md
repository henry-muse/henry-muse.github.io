# emu — notes for AI agents

`emu/` is VintageGadgetHK's standalone Doctor/FDS/.nes emulator page
(<https://henry-muse.github.io/emu/>). This README is for an AI agent
asked to make a **single self-contained HTML file with a game embedded**
(a private test page the user can just open and play), or to reuse the
emu cores elsewhere.

## Hard rules

- **Never commit, push or publish a ROM, converted disk sides, or a
  BIOS.** An embedded-game HTML contains the game data, so it is
  private-only: hand it to the user as a file, never put it in this
  repo or on GitHub Pages. The public emu page itself ships no game
  and no BIOS; the user supplies their own files there.
- Keep credits/licences: Doctor/FDS core is adapted from
  NintendulatorNRS (Quietust/NewRisingSun), GPL v2, source in
  `source/gd_emu.cpp`; `.nes` runs on jsnes (Ben Firshman et al.,
  Apache-2.0, `LICENSE-jsnes`) plus `extra-mappers.js`. Keep the
  licence header comment when inlining `emu-core.js`.
- Credit VintageGadgetHK on the page.

## Files here

| File | What it is |
|---|---|
| `index.html` | The emu page (file pickers, BIOS boot, disk insert/eject, RAM dump, floating touch joystick + A/B). |
| `emu-core.js` | Emscripten build of the Doctor/FDS core. Defines global `createGD()`. WASM is inlined, so it works from `file://`. |
| `jsnes.min.js` | jsnes for `.nes` files. Defines global `jsnes`. |
| `extra-mappers.js` | Extra mappers on top of jsnes. Defines global `emuExtraMappers` with `loadNES(nes, uint8array)` returning the mapper number. Expansion audio is silent. |
| `source/gd_emu.cpp` | Core source (GPL v2). |

## Which core for which game

- **Converted Doctor disk sides** (`.A`, `.B`, … from gdconv) or FDS
  sides → Doctor core (`emu-core.js`), route A below. Sides load
  directly (HLE, no BIOS needed) via `_gd_add_side` + `_gd_load_sides`.
- **Original `.nes` ROM** → jsnes + extra-mappers, route B below.
- **BIOS boot / real disk-insert flow** → only on the public emu
  page, with a BIOS the user supplies. Never embed a BIOS.

## Route A: embed Doctor sides in one HTML

Build the file by concatenation — do not hand-edit base64:

1. HTML head + CSS + `<canvas id="screen" width="256" height="240">`
   + a log line + touch/keyboard controls (copy the floating
   joystick + A/B markup/CSS/JS from `index.html`, or simple buttons).
2. `<script>` + the whole of `emu-core.js` + `</script>`
3. `<script>` with the game: sides as base64 strings **in loader
   order** (`.A` first), decoded and fed to the core:

```js
var SIDES = ["<base64 of .A>", "<base64 of .B>", /* ... */];
var buttons = 0, core = null;
function b64(s){var bin=atob(s),a=new Uint8Array(bin.length);
  for(var i=0;i<bin.length;i++)a[i]=bin.charCodeAt(i);return a;}
createGD().then(function(m){
  core = m; m._gd_init(); m._gd_clear_sides();
  SIDES.forEach(function(s){
    var by=b64(s), p=m._malloc(by.length);
    m.HEAPU8.set(by,p); m._gd_add_side(p,by.length); m._free(p);
  });
  var ok = m._gd_load_sides();   // 1 = loaded, 0 = failed
  document.getElementById('log').textContent =
    ok ? '行緊，撳 Start 玩。' : '載入失敗';
  // frame loop: see "Frame loop" below; per frame:
  //   m._gd_set_buttons(0, buttons); m._gd_run_frame();
  //   framebuffer: m.HEAPU8.subarray(fb, fb+256*240*4), fb=m._gd_framebuffer()
  //   audio: drain _gd_audio_data/_gd_audio_length, then _gd_audio_clear()
});
```

Button bitmask for `_gd_set_buttons(0, buttons)`:
A=1, B=2, Select=4, Start=8, Up=16, Down=32, Left=64, Right=128.
Keyboard convention: arrows/WASD, X/K=A, Z/J=B, Enter=Start,
Shift=Select. Track keyboard, touch buttons and joystick as
separate bit sources and OR them, so releasing one input does not
clear another.

Doctor audio samples are unipolar 0..1 at 48 kHz: DC-block them
(`dcO = x - dcP + 0.995*dcO`) or every buffer edge clicks. Queue
2048-sample chunks back-to-back with ~90 ms lead, and only start the
AudioContext after a user gesture (pointerdown).

## Route B: embed a .nes ROM in one HTML

Same shape: inline `jsnes.min.js`, then `extra-mappers.js`, then:

```js
const B64 = "<base64 of the .nes file>";
const bin = atob(B64);
const rom = Uint8Array.from(bin, c => c.charCodeAt(0));
let frame = null, audioBuf = [];
const nes = new jsnes.NES({
  onFrame: f => { frame = f; },
  onAudioSample: (l, r) => { audioBuf.push((l + r) / 2); },
});
emuExtraMappers.loadNES(nes, rom);   // not nes.loadROM(): extra mappers
// per frame: nes.frame(); frame is 256*240 packed 0xRRGGBB ints.
// buttons: nes.buttonDown(1, jsnes.Controller.BUTTON_A) etc.
// jsnes audio is bipolar: do NOT DC-block it.
```

## Frame loop (both routes — do not skip this)

Never run one frame per `requestAnimationFrame`: on 90/120/144 Hz
screens the game and sound run 1.5–2.4× too fast. Use an accumulator
at NTSC rate, at most 4 frames per rAF, dropping leftover time:

```js
let last = 0, acc = 0;
function loop(now){
  requestAnimationFrame(loop);
  if(!last) last = now;
  acc += Math.min(now - last, 100); last = now;
  let n = 0;
  while(acc >= 1000/60.0988 && n < 4){ runOneFrame(); acc -= 1000/60.0988; n++; }
  if(n === 4) acc = 0;
}
requestAnimationFrame(loop);
```

Canvas is 256×240, `image-rendering: pixelated`, CSS width
`min(96vw, 768px)`. The Doctor core already blacks the outer 8 px
(TV overscan); do not add your own cropping.

## Build + verify checklist

Generate the file with a script (read sides/ROM, base64-encode,
concatenate) rather than pasting data by hand, then verify before
handing it over:

1. Embedded payloads hash-match the source files (decode the base64
   back and compare SHA-256 per side / ROM).
2. Inline script passes `node --check`.
3. Headless run: load the core in Node, feed the same sides, run
   ~3600 frames, confirm `_gd_load_sides()` returned 1 and the
   framebuffer is non-black (count non-black pixels). For `.nes`,
   same idea with jsnes `nes.frame()`.
4. State the proof level honestly (emulator-proven vs real-hardware
   proven) and any known garble on the page itself.
5. Deliver as a private file only. If the user wants it public, use
   the empty-shell pattern instead: public page + user drags in
   their own legal ROM/sides, nothing stored or uploaded.
