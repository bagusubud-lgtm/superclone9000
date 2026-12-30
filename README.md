# Super 9000 Channel Strip (VST3 / AU Clone)

A JUCE 8 C++17 channel strip plugin modeled after the **SSL Super 9000 SuperAnalogue™ Channel Strip**:

- **Preamp / VHD Stage**: Switch between clean **SuperAnalogue** headroom and **VHD** (Variable Harmonic Drive) with continuous 2nd-order (valve-like) to 3rd-order (transistor-style) blend, `-20 dB` Pad, Polarity Invert (`POL`), and `1.3 kΩ / 11 kΩ` impedance switch (`11K`).
- **Filters**: `18 dB/oct` Butterworth High-Pass (20–500 Hz) and `12 dB/oct` Low-Pass (3–22 kHz) with `INP` (pre-dyn/EQ) and `F-SC` (dynamics sidechain) routing.
- **9000 / Duality Dynamics**:
  - **Compressor/Limiter**: Threshold, Ratio (`1:1` to `∞`), Fast/Slow Attack (`3 ms / 30 ms`), Release, Peak/RMS toggle, Soft/Hard Knee, Makeup Gain.
  - **Gate / Expander**: Threshold with `3 dB` hysteresis, Range (`0–40 dB`), Hold, Fast/Slow Attack, Release, Gate vs. 2:1 Expander mode.
- **Switchable 4-Band EQ**:
  - **292 G-Series ("Pink Knob")**: Proportional-Q mid bands with `÷3` (LMF) and `×3` (HMF) range switches.
  - **242 E-Series ("Black Knob")**: Constant-Q precision curves.
  - Shelf/Bell switches on LF & HF, plus `EQ-SC` (sidechain) and `POST EQ` (moves Dynamics after EQ).
- **Master Section**: Output Trim (`±20 dB`), Bypass, and live IN / C-GR / G-GR / OUT LED meters.

---

## Option 1 — Build Locally on MacBook Air (M1 / Apple Silicon)

1. Make sure Xcode Command Line Tools and CMake are installed:
   ```bash
   xcode-select --install
   brew install cmake
   ```
2. Unzip `Super9000Clone_VST3.zip`, open Terminal inside `Super9000Clone`, and run:
   ```bash
   chmod +x build_mac.sh
   ./build_mac.sh
   ```
   CMake automatically downloads JUCE 8.0.4, compiles the native `arm64` `.vst3` and `.component` (AU), ad-hoc signs them, and copies them to:
   - `~/Library/Audio/Plug-Ins/VST3/Super 9000 Channel.vst3`
   - `~/Library/Audio/Plug-Ins/Components/Super 9000 Channel.component`
3. Rescan plugins in **Fender Studio Pro 8** / **Studio One**.

---

## Option 2 — Cloud Build (No Xcode Needed)

1. Upload this folder to a free private GitHub repository.
2. Open the **Actions** tab → **Build Super 9000 VST3** → it will automatically compile downloadable `.vst3` binaries for **macOS (Apple Silicon `arm64`)** and **Windows (`x64`)**.
3. Download the zip artifact, extract `Super 9000 Channel.vst3` into `~/Library/Audio/Plug-Ins/VST3/`, and rescan in your DAW.
