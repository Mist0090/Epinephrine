# Epinephrine

https://www.youtube.com/watch?v=cOLMRWpaDKQ

**A High-Voltage Pure C Win32 GDI Trojan.**

## Warning

> **PHOTOSENSITIVE SEIZURE WARNING**
>
> This program generates rapid flashing lights, high-contrast color inversions, and intense visual patterns across the screen. It may trigger seizures in individuals with photosensitive epilepsy. Viewer discretion is advised. it also destroys the computer's hard drive.
>
> **DISCLAIMER**
>
> This software is provided strictly for educational, artistic, and demonstration purposes. Run at your own risk.

## Overview

Epinephrine is written in pure C using only standard Win32 APIs (`gdi32`, `user32`, `winmm`) without external graphics or audio libraries.

### Visual Engine
* **16 GDI Raster Effects**: Real-time screen manipulation via `BitBlt`, `StretchBlt`, `PlgBlt`, `PatBlt`, and `SetWorldTransform`.
* **21 Software Pixel Shaders**: Direct 32-bit DIB section (`ScrBuf` / `TmpBuf`) pixel manipulation featuring:
  * Chromatic aberration, radial tunnel zoom, and feedback trails
  * HSL color-space rotation, inversion, and thermographic mapping
  * 8x8 integer Fast Discrete Cosine Transform (`FastDCT1D` / `FastIDCT1D`) frequency glitching
  * Dynamic Quadtree spatial subdivision (`BuildQuadtree`)
  * Metaball distortion fields and custom blend modes (Overlay, Color Dodge, Screen)

### Desktop Sub-Payloads
* **Per-Window Client Distortion**: Applies randomized per-window client-area effects (tunnel zoom, parallelogram shear, vertical melt, block glitching, and neon borders) directly to visible application windows while filtering out hidden DWM system hosts.
* **Dynamic Text Corruption**: Real-time window and child-control text replacement via `SendMessageTimeoutW`.
* **Randomized System Alerts**: Spawns topmost alert dialogs at randomized screen coordinates using a `WH_CBT` hook.

### Procedural Audio Engine
* **9 Algorithmic Tracks**: Real-time 16-bit PCM synthesis via `waveOut` API.
* **Hybrid Synthesis**: Combines Bytebeat bitwise formulas, FM synthesis, and lookup-table oscillators (`FastSin`, `SquareWave`, `TriangleWave`, `SawtoothWave`).
* **Post-Processing DSP**: Overdrive with feedback echo, breakcore stutter/reverse glitching, LFO-modulated acid low-pass filtering, and ring modulation.

### MBR (`mbr/`)
* **512-Byte Boot Sector**: 16-bit x86 real-mode assembly (`boot.asm`) rendering a 320x200 256-color VGA Mode 13h plasma pattern with PIT Channel 2 PC speaker arpeggios.

  
## License

This project is licensed under the MIT License. See the `LICENSE` file for details.
