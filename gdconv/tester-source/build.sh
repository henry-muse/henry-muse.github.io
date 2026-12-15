#!/bin/bash
# Rebuild ../tester-core.js (single-file WASM) with Emscripten.
set -e
source ~/workspace/emsdk/emsdk_env.sh >/dev/null 2>&1 || true
cd "$(dirname "$0")"
EXPORTS='["_gd_init","_gd_clear_sides","_gd_add_side","_gd_load_sides","_gd_load_nes","_gd_reset","_gd_hard_reset","_gd_loaded","_gd_status","_gd_error","_gd_set_buttons","_gd_run_frame","_gd_framebuffer","_gd_audio_data","_gd_audio_length","_gd_audio_clear","_gd_pc","_gd_frame_count","_gd_mode","_gd_dump_build","_gd_dump_data","_malloc","_free"]'
RUNTIME='["UTF8ToString","HEAPU8","HEAPF32"]'
em++ -std=c++17 -O2 -Iinclude \
  src/gd_emu.cpp src/CPU.cpp src/PPU.cpp src/APU.cpp src/Filter.cpp \
  -o /tmp/tester-core-raw.js -sMODULARIZE=1 -sEXPORT_NAME=createGD \
  -sSINGLE_FILE=1 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=16777216 \
  -sEXPORTED_FUNCTIONS="$EXPORTS" -sEXPORTED_RUNTIME_METHODS="$RUNTIME"
{
  echo '/* Tester core: GPL v2. Corresponding source and licence: tester-source/ (see tester-source/README.md and tester-source/COPYING). */'
  cat /tmp/tester-core-raw.js
} > ../tester-core.js
ls -lh ../tester-core.js
