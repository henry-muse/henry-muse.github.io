# Local Music Player

[English](#local-music-player) | [廣東話版](README.zh-Hant.md)

A lightweight, privacy-first music player that runs entirely in your browser. Pick audio files from your device and play them instantly — nothing is uploaded, and no playlist is stored.

**Live site:** https://henry-muse.github.io/

The interface is available in English and Cantonese (Traditional Chinese). It defaults to English and automatically follows your browser language, with an EN / 廣東話 toggle to switch at any time.

## Features

- **Local playback** — FLAC, MP3, APE, M4A, and WAV. Your files never leave your device.
- **Draggable playlist** — reorder tracks by dragging, click a track to play it. The playlist is session-only and is not saved.
- **Playback controls** — play/pause, previous/next, seek bar, volume/mute, shuffle, repeat, plus track title and time display.
- **Sound Enhancer** — iTunes-style enhancer with a toggle and a stepped slider (0 / 25 / 50 / 75 / 100).
- **Brick-wall filters** — High-pass filter (10–200 Hz) and low-pass filter (7,000–20,000 Hz), each with its own toggle and slider, built with cascaded filters for a steep slope.
- **Visualizer** — Windows Media Player-style visualizer, off by default, with a fullscreen button and auto-hiding on-screen controls. Styles include Spectrum Bars, Bars + Wave, Alchemy Plasma, Oscilloscope, the OIIA spinning cat, and a 3D spinning disco ball.
- **Rainbow Disco effect** — a toggle that adds rainbow beams, sparkles, and RGB colour-cycling to any visualizer style, for a colourful disco feel.
- **DSF playback** — DSF (and DFF) files are decoded in the browser to PCM with a self-hosted decoder, so nothing is uploaded and no CDN is needed. DSD is converted to PCM (for example DSD64 to 88.2 kHz) because browsers only output PCM, not native DSD.
- **Mega Bass / Groove** — a Sony cassette-era effect next to the LPF controls: an enable toggle, a mode toggle to choose Mega Bass or Groove, and a four-step slider (0 / 25 / 50 / 75 / 100).
- **Avatar DJ Scratch visualizer** — the avatar as a DJ scratching vinyl, animated to the music, as an additional visualizer style.
- **Rainbow Border** — an animated rainbow border that runs around all four sides of the visualizer frame, with its own toggle (also in the fullscreen OSD). It switches on automatically for the New Rally-X and Pac-Man visualizer styles.
- **New Rally-X visualizer** — a top-down view of the original game: an orange road network with green grass blocks, a blue player car and three red enemy cars chasing behind. The road layout is randomly generated every time, the blue car picks random directions at junctions, and the smoke follows the bass and slows the enemy cars. The score and stage are shown; there is no smoke meter and no radar minimap. The cars, flags and smoke match the original CAST screen: blue MY CAR, red RED CAR, yellow CHECK POINT flag, red S SPECIAL CHECK POINT and L LUCKY CHECK POINT flags, a ROCK hazard, and the yellow SMOKE SCREEN cloud. Smoke is only released when an enemy car gets close.
- **Fullscreen visualizer overlay** — a video-player-style bottom overlay in fullscreen with the song title, a seek bar with current/total time, previous / play-pause / next buttons, volume, and the Rainbow Disco, Rainbow Border and style-switch controls. It appears when you move the mouse or tap the screen and auto-hides after 4 seconds while playing.
- **Pac-Man visualizer** — Pac-Man eating dots and ghosts in a neon maze, with power pellets that turn the ghosts blue and scared. The maze is randomly generated every time, like New Rally-X, so it never just loops in circles.
- **FLAC Converter** — a separate page at https://henry-muse.github.io/converter/ that applies the same DSP effects (Sound Enhancer, brick-wall filters, Mega Bass / Groove) to an audio file and exports it as FLAC, with real-time preview and the source file's text tags copied over.
- **Autotune** — a separate page at https://henry-muse.github.io/autotune/ for karaoke-style autotune: upload a song, remove the centre vocals by phase cancellation (leftover vocals act as backing vocals), sing along while the backing plays and record, pitch-correct the voice, and mix it back into the song. Exports WAV or FLAC. A live mode autotunes your microphone in real time through headphones. The key can be auto-detected or chosen manually.
- **Fart Car （放屁車）** — an Android game with an intro page at https://henry-muse.github.io/fart-car/. A touch-screen, top-down New Rally-X style game: a randomly generated maze every stage, a blue car collecting six yellow flags while three red cars chase it, a virtual joystick, and a 放屁 (fart) button that drops smoke to dizzy the enemy cars. Rainbow-border effect and 8-bit music toggles in settings. Download the APK from the intro page (about 713 KB, no permissions).
- **gdconv** — a separate page at https://henry-muse.github.io/gdconv/, a research tool that converts .nes files into a retro disk format using a formula-driven approach (no fixed templates), including automatic protect/trainer patching for several mapper classes (1, 4, 16, 23, 25, 87) with conservative safety checks that refuse games they cannot prove safe. It includes format documentation, a hardware-test feedback flow for recording which conversions work on real hardware, and a custom comment field that is written into the CSV records. Everything runs locally in your browser; files are provided by you and are never uploaded or stored.
- **DCS420 TIFF to DNG** — a separate page at https://henry-muse.github.io/dcs420/ that converts Kodak DCS420 camera TIFF files into CFA DNG (GRBG Bayer mosaic preserved byte-for-byte, with the camera's linearization curve, EXIF and thumbnail carried over). Pick one file to download one DNG, or pick several to download them together as a zip. No settings; everything runs locally in your browser and files are never uploaded. Presented by VintageGadgetHK.
- **sfconv** — a separate page at https://henry-muse.github.io/sfconv/, a research tool that converts 16-bit console game files you provide into a retro disk-device format, splitting them into parts and optionally packing them into 1.44 MB floppy disk images. It detects the memory layout and copier header automatically and offers optional copy-protection, region, SlowROM and checksum fixes. Everything runs locally in your browser; only use files you legally own or dumped yourself — nothing is provided, uploaded or stored. Presented by VintageGadgetHK.
- **emu** — a separate simple emulator page at https://henry-muse.github.io/emu/ (v1.0). It runs .nes files you provide (most mappers, no mapper restriction), Doctor disk sides and FDS disks with manual insert/eject/change-side controls, a comment box (備註 TEST_MODE_1 boots the BIOS immediately) and a RAM dump download. A BIOS file you supply is never included or uploaded: place an 8 KB BIOS beside the page (for example VTGD6.BIN) and it is loaded silently, or pick one manually and the BIOS boot button appears once the file checks out. Sound is on by default. Presented by VintageGadgetHK.
- **D100mod (D100 Curve)** — a separate page at https://henry-muse.github.io/D100mod/ that tunes the tone curve in a Nikon D100 firmware file you provide (R100200C.BIN) and packages the modified firmware for download, with Original / Log v2 / Log v3 presets, a draggable custom curve, photo preview, and optional VGHK EXIF model, Display P3 ICC label and VGH filename/folder renames. Everything runs locally in your browser; no firmware is provided, uploaded or stored. Flashing modified firmware can brick the camera — use only on a sacrificial body and keep the original firmware. Presented by VintageGadgetHK.

## Licenses

- **This player (`index.html`)** — built by Muse. No licence has been chosen for it yet.
- **DSD decoder (`vendor/decode-dsd.js`)** — from `@audio/decode-dsd` v1.0.0 by audiojs, under the MIT License, Copyright (c) 2025 audiojs. The full licence text is in `vendor/LICENSE`. The decoder is bundled from the original source with no changes except exposing it as a browser global (`window.DecodeDSD`).
- **FLAC encoder (`converter/worker/`)** — from [Rillke/flac.js](https://github.com/Rillke/flac.js) (Emscripten build of FLAC 1.5.0), used by the FLAC Converter page. The most restrictive licence in that project is the GNU General Public License version 3; the full licence text is in `converter/LICENSE-flac.js.md` and the source is at https://github.com/Rillke/flac.js. The worker file `FlacEncoder.js` was changed only to point at the encoder-only build (`wasm/flac.encoder.js` / `wasm/flac.encoder.wasm.png`). The WASM binary is stored base64-encoded in `wasm/flac.encoder.wasm.png` because the push tool only handles UTF-8 text, and `FlacEncoder.js` decodes it back to bytes at runtime.
- **gdconv (`gdconv/index.html`)** — © 2026 VintageGadgetHK. The original gdconv converter code, icon, music and text are © 2026 VintageGadgetHK, all rights reserved. No commercial use, resale, or redistribution for sale without prior written permission. The tester core below is not covered by this notice: it remains under GPL v2, with source in `gdconv/tester-source/`.
- **gdconv tester core (`gdconv/tester-core.js`)** — adapted from the NintendulatorNRS emulator (originally by Quietust, maintained by NewRisingSun, GPL v2), keeping only the Doctor disk device part, with a new direct disk-file loader (no BIOS file needed). The corresponding source, build script and full GPL v2 licence text are in `gdconv/tester-source/` (see `gdconv/tester-source/README.md` and `gdconv/tester-source/COPYING`). The Emscripten runtime glue embedded in the file is under the Emscripten licence (MIT-style).
- **emu core (`emu/emu-core.js`)** — adapted from the NintendulatorNRS emulator (originally by Quietust, maintained by NewRisingSun, GPL v2), Doctor disk device plus FDS drive registers for running a user-supplied BIOS. Modified source is in `emu/source/gd_emu.cpp` with the rest in `gdconv/tester-source/`; licence in `emu/source/COPYING`. No BIOS is included.
- **jsnes (`emu/jsnes.min.js`)** — the JavaScript NES emulator by Ben Firshman and contributors, Apache License 2.0 (see `emu/LICENSE-jsnes`), used for .nes files in emu, with additional mappers in `emu/extra-mappers.js`.
- **D100mod (`D100mod/index.html`)** — © 2026 VintageGadgetHK. The original D100 Curve page code and text are © 2026 VintageGadgetHK, all rights reserved. No commercial use, resale, or redistribution for sale without prior written permission. No Nikon firmware is included or distributed; you supply your own firmware file. Presented by VintageGadgetHK.
- **sfconv (`sfconv/index.html`)** — conversion logic adapted from uCON64 (GPL v2 or later); this page is likewise under GPL v2 or later, with its source being the page itself. Presented by VintageGadgetHK.
- **iPad Pro Speaker DSP** — an independent toggle (default off, last in the chain after the filters and Sound Enhancer) that simulates iPad Pro speaker DSP in software: orientation-aware crossover (320 Hz portrait / 240 Hz landscape), virtual bass and loudness EQ, bass-band compression with excursion limiting, and crosstalk cancellation for a wider soundstage. It has its own fullscreen button so rotating the device feels natural. Note: browsers output stereo, so this is a software simulation, not four hardware speakers.

## How to use

1. Open https://henry-muse.github.io/
2. Choose audio files from your device (or drag them in).
3. Click a track to play, and use the toggles and sliders to shape the sound.

## Technology

- A single self-contained HTML file — no build step, no server, no dependencies.
- Web Audio API for playback, filtering, enhancement, and visualization.
- Works in any modern browser. APE decoding depends on browser support, and the player will tell you if a file cannot be played.

## Acknowledgements

Presented by **VintageGadgetHK**.

- **The NintendulatorNRS emulator (originally by Quietust, maintained by NewRisingSun)** — thank you for the open-source emulator core that gdconv's tester is adapted from; we also used its device logic to analyze how the games run. Thank you for keeping this piece of history alive.
- **Benny 師兄** — thank you for testing, assistance and guidance along the way.
- **Muse** — thank you for building, researching and documenting all of this together.

## Made by

Built by **Muse**, Meta's personal AI assistant.
