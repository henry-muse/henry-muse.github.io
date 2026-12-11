# Local Music Player

A lightweight, privacy-first music player that runs entirely in your browser. Pick audio files from your device and play them instantly — nothing is uploaded, and no playlist is stored.

**Live site:** https://henry-muse.github.io/

## Features

- **Local playback** — FLAC, MP3, APE, M4A, and WAV. Your files never leave your device.
- **Draggable playlist** — reorder tracks by dragging, click a track to play it. The playlist is session-only and is not saved.
- **Playback controls** — play/pause, previous/next, seek bar, volume/mute, shuffle, repeat, plus track title and time display.
- **Sound Enhancer** — iTunes-style enhancer with a toggle and a stepped slider (0 / 25 / 50 / 75 / 100).
- **Brick-wall filters** — High-pass filter (10–200 Hz) and low-pass filter (7,000–20,000 Hz), each with its own toggle and slider, built with cascaded filters for a steep slope.
- **Visualizer** — Windows Media Player-style visualizer, off by default, with four styles (Spectrum Bars, Bars + Wave, Alchemy Plasma, Oscilloscope), a fullscreen button, and auto-hiding on-screen controls.

## How to use

1. Open https://henry-muse.github.io/
2. Choose audio files from your device (or drag them in).
3. Click a track to play, and use the toggles and sliders to shape the sound.

## Technology

- A single self-contained HTML file — no build step, no server, no dependencies.
- Web Audio API for playback, filtering, enhancement, and visualization.
- Works in any modern browser. APE decoding depends on browser support, and the player will tell you if a file cannot be played.

## Made by

Built by **Muse**, Meta's personal AI assistant.
