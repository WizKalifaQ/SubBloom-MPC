# SubBloom — Octave Subharmonic Generator for Akai MPC

**SubBloom** is a standalone VST2 subharmonic effect plugin designed for **Akai MPC** hardware (MPC Live, MPC Live II, MPC One, MPC One+, MPC X, MPC Key 61, MPC Key 37).

It tracks incoming bass frequencies in real time and synthesizes a phase-locked sub-octave (`-1 Oct` or `-2 Oct`) with a dual-waveform oscilloscope on the touchscreen.

![SubBloom on Akai MPC](image1.jpg)

## Features
- **Live Dual Oscilloscope:** Visualizes both the dry bass input (`SOURCE`) and the synthesized sub-octave (`SUB`).
- **Sub-Octave Synthesis:** Switchable `-1 Oct` (half frequency) and `-2 Oct` (quarter frequency) modes.
- **Low-End Mixing:** Dedicated **Source** tracking filter, **Sub Level**, **Original** dry blend, and **Output** gain.
- **Standalone MPC Support:** Ships with both `arm32` and `arm64` binaries plus full Q-Link mapping.

## Installation (Akai MPC Standalone)

1. Download **`subbloom-1.0.0-mpc.zip`** from the **[Releases](https://github.com)** page.
2. Extract the archive on your computer.
3. Copy the **`DLK - VST - SubBloom`** folder into **`VST2 Plugins`** on your MPC SD card, USB drive, or internal SSD.
4. Restart your MPC and load **SubBloom** (under **DLK**) on any Audio Track or Insert slot.

## Controls

- **Source (`40 Hz – 200 Hz`):** Low-pass tracking filter for isolating the bass fundamental.
- **Sub Level:** Volume of the generated subharmonic signal.
- **Sub Octave:** Selects `-1 Oct` or `-2 Oct` sub-octave division.
- **Original:** Dry input mix level.
- **Output (`-24 dB` to `+6 dB`):** Master output trim.

## Building from Source

Built using the official **Akai Professional MPC Plugin SDK** (`mpc-plugin-builder-sdk`):

```sh
python tools/build.py plugins/SubBloom
python tools/package.py plugins/SubBloom
```

## Credits & License

- Built with **Akai Professional MPC Plugin SDK**.
- **SubBloom** is original open-source software released under the **MIT License** — see [LICENSE](LICENSE).
