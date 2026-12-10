# SubBloom — Octave Subharmonic Generator for Akai MPC

**SubBloom** is a native VST2 subharmonic synthesizer/effect plugin built for standalone **Akai MPC** hardware (MPC Live, MPC Live II, MPC One, MPC One+, MPC X, MPC Key 61, MPC Key 37).

It tracks the incoming low-end frequency in real time and generates a phase-locked sub-octave harmonic (-1 Oct or -2 Oct) with a live dual-waveform oscilloscope display (SOURCE vs SUB).
![SubBloom on Akai MPC](image1.jpg)

---

## Features
- **Real-Time Dual Oscilloscope:** Displays the incoming bass waveform (SOURCE) alongside the generated subharmonic (SUB) on the MPC touchscreen.
- **Sub-Octave Generator:** Selectable -1 Oct (half frequency) and -2 Oct (quarter frequency) subharmonic synthesis.
- **Clean Low-End Blend:** Independent **Source** tracking filter, **Sub Level**, **Original** dry blend, and **Output** trim.
- **Native Hardware Support:** Includes both rm32 and rm64 binaries with full Q-Link mapping.

---

## Installation (Akai MPC Standalone)

1. Download the latest **subbloom-*-mpc.zip** from the **[Releases](../../releases)** page.
2. Unzip the archive on your computer.
3. Copy the **DLK - VST - SubBloom** folder into the **VST2 Plugins** folder on your MPC's SD card, USB drive, or internal SATA SSD.
   *(If the VST2 Plugins folder does not exist in the root of your drive, create it).*
4. Safely eject the drive, insert it into your MPC, and restart the MPC.
5. Open any Audio Track or Plugin Insert slot and select **SubBloom** under **DLK**.

---

## Controls

| Parameter | Description |
| :--- | :--- |
| **Source** | Low-pass tracking frequency (40 Hz – 200 Hz) for isolating the bass fundamental. |
| **Sub Level** | Output level of the generated subharmonic signal. |
| **Sub Octave** | Selects subharmonic division (-1 Oct or -2 Oct). |
| **Original** | Mix level of the dry input signal. |
| **Output** | Master output gain (-24 dB to +6 dB). |

---

## Building from Source

This plugin is built using [mpc-plugin-builder-sdk](https://github.com):

`ash
# Copy plugins/SubBloom into your mpc-plugin-builder-sdk/plugins/ directory, then run:
python tools/build.py plugins/SubBloom
python tools/package.py plugins/SubBloom
`

## License

Released under the [MIT License](LICENSE).
