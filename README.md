# SubBloom — Octave Subharmonic Generator for Akai MPC

**SubBloom** is a standalone VST2 subharmonic effect plugin built for **Akai MPC** hardware (MPC Live, MPC Live II, MPC One, MPC One+, MPC X, MPC Key 61, MPC Key 37, Force, MPC Live III, MPC XL).

It tracks incoming low-end frequencies in real time and synthesizes phase-locked sub-octaves (**`-1 Oct`**, **`-2 Oct`**, or **`BOTH`** simultaneously) with a live 64-column dual-waveform oscilloscope on the touchscreen.

![SubBloom on Akai MPC](image1.jpg)

## Features
- **Live 64-Column Dual Oscilloscope:** Visualizes both the incoming dry bass waveform (`SOURCE`) and the synthesized subharmonic (`SUB`) in real time with dynamic frequency readouts.
- **3 Sub-Octave Modes:** Switchable **`-1 Oct`** (half frequency), **`-2 Oct`** (quarter frequency), and **`BOTH`** (simultaneous 1-octave + 2-octave subharmonic layering).
- **Phase-Locked Low-End Engine:** Zero-crossing frequency tracking with Biquad low-pass isolation for clean, punchy sub-bass without muddiness.
- **Full Hardware Integration:** Includes both `arm32` and `arm64` binaries, touchscreen `< >` octave selector arrows, and Q-Link mapping.

## Installation (Akai MPC Standalone)

> **Requirement:** MPC OS **3.10.1** or later with **External Plugin Support** enabled (`Preferences → Enhancements (Beta) → Enable Enhancements` & `External Plugin Support`).

1. Download **`subbloom-1.0.0-mpc-sdk.zip`** from the **[Releases](https://github.com)** page.
2. Extract the archive on your computer.
3. Copy the **`DLKRaw - VST - SubBloom`** folder into **`VST2 Plugins`** on your MPC SD card, USB drive, or internal SSD.
4. Restart your MPC and load **SubBloom** (under **DLKRaw** in *External Plugins*) on any Audio Track, Drum Program, or Insert slot.

## Controls

- **Source (`50 Hz – 300 Hz`):** Low-pass tracking filter frequency for isolating the bass fundamental (default: `90 Hz`).
- **Sub Level (`0% – 100%`):** Output volume of the generated subharmonic signal.
- **Sub Octave (`-1 Oct` / `-2 Oct` / `BOTH`):** Selects 1-octave down, 2-octaves down, or dual-octave layering.
- **Original (`0% – 100%`):** Dry input signal mix level.
- **Output (`-12.0 dB` to `+12.0 dB`):** Master output gain trim.

## Building from Source

Built using the official **Akai Professional MPC Plugin SDK** (`mpc-plugin-builder-sdk`):

```sh
python tools/build.py plugins/SubBloom
python tools/package.py plugins/SubBloom
```

## Credits & License

- Built with **Akai Professional MPC Plugin SDK**.
- **SubBloom** is original open-source software released under the **MIT License** — see [LICENSE](LICENSE).
