# Tester core source / 測試核心源碼

This directory contains the corresponding source for `../tester-core.js`,
the tester core used by gdconv. It is adapted from the NintendulatorNRS emulator
(originally by Quietust, maintained by NewRisingSun, GPL v2), keeping only
the Doctor disk device part. The full licence
text is in `COPYING` in this directory.

呢個目錄係 `../tester-core.js`（gdconv 測試核心）嘅對應源碼。核心改編自
NintendulatorNRS 模擬器（Quietust 原作、NewRisingSun 維護，GPL v2 授權），
只保留博士磁碟裝置部分。授權全文喺呢個目錄嘅
`COPYING`。

## Layout / 結構

- `src/gd_emu.cpp` — new platform layer, Doctor device implementation and
  direct disk-file loader (no BIOS file is needed or used).
- `src/CPU.cpp`, `src/PPU.cpp`, `src/APU.cpp`, `src/Filter.cpp` — upstream
  core files with small portability edits (narrow debug strings,
  fixed-width integer types, `register` keyword removal, SSE guard).
- `include/` — upstream headers plus small shim headers replacing the
  original GUI/platform layer.
- `build.sh` — rebuilds `../tester-core.js` with Emscripten (`em++` on
  PATH), single-file WASM output.

- `src/gd_emu.cpp` — 新增平台層、博士裝置實作同直接磁碟檔案載入器
  （唔需要、亦唔會用任何 BIOS 檔案）。
- `src/CPU.cpp`、`src/PPU.cpp`、`src/APU.cpp`、`src/Filter.cpp` —
  上游核心檔案，加咗少量可移植性修改（窄字串 debug、固定闊度整數型別、
  移除 `register` 關鍵字、SSE 保護）。
- `include/` — 上游標頭檔，加少量取代原 GUI／平台層嘅 shim 標頭檔。
- `build.sh` — 用 Emscripten（`em++` 喺 PATH）重建 `../tester-core.js`，
  單檔 WASM 輸出。

## Licence / 授權

GPL v2 — see `COPYING`. The Emscripten runtime glue embedded in
`tester-core.js` is under the Emscripten licence (MIT-style).

GPL v2 — 見 `COPYING`。`tester-core.js` 入面嘅 Emscripten runtime glue
係 Emscripten 授權（MIT 類）。
