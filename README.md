# LUXXETUNE — real-time vocal pitch correction (VST3)

Original plugin (JUCE 7 / C++17), inspired by the workflow of automatic pitch correctors. All branding, UI and DSP are original.

## Get the installer (easiest)
**Option A – GitHub (no tools on your PC):**
1. Create a free GitHub repo and upload this whole folder.
2. Open the *Actions* tab → *Build LUXXETUNE installer* → *Run workflow*.
3. Download the `LUXXETUNE_Setup` artifact → run `LUXXETUNE_Setup.exe`.

**Option B – build locally on Windows:**
1. Install Visual Studio 2022 (workload *Desktop development with C++*), CMake, Git, and Inno Setup 6.
2. Double-click `build_windows.bat` (first run downloads JUCE, ~5–10 min).
3. Result: `installer\Output\LUXXETUNE_Setup.exe`.

The installer copies `LUXXETUNE.vst3` to `C:\Program Files\Common Files\VST3`. In FL Studio: *Options → Manage plugins → Find installed plugins*.

## Controls
| Control | Meaning |
|---|---|
| Key / Scale | 12 keys; Chromatic, Major, Minor, Custom (Custom shows 12 note toggles on the graph) |
| Mode | Natural (uses Retune/Humanize/Strength) or Robotic (instant snap, hard-tune effect) |
| Retune Speed 0–100 | 100 = instant, 0 = very slow glide |
| Humanize 0–100 | keeps natural vibrato / micro-movement around the target note |
| Strength 0–100 % | how far the pitch is pulled toward the target |
| Formant ±6 st | moves vocal-tract character independently of pitch |
| Dry/Wet, Input, Output | mix and gain (±24 dB) |
| MIDI TARGET | when on, held MIDI notes become the target notes |
| Settings | reference pitch (A4), about |

## How it works
* **Pitch detection:** YIN on a ~16 kHz decimated signal, 70 Hz–1 kHz, ~4 ms update, median-filtered.
* **Correction:** target = nearest enabled scale note (with hysteresis) or held MIDI note; correction in semitones is smoothed by the retune-speed time constant.
* **Shifting:** pitch-synchronous overlap-add (2-period Hann grains) so formants are preserved; grains are resampled for the Formant control.
* **Latency:** ~22 ms, reported to the host (plugin delay compensation).

## Verified
`tests/test_dsp.cpp` (no JUCE needed) tests the detector + shifter on synthetic voices at 44.1/48 kHz, 110–700 Hz:
detection error ≲ 2 cents, shifted pitch within ~4 cents of target, level change < 0.5 dB.
Run: `g++ -O2 -std=c++17 -ISource tests/test_dsp.cpp -o t && ./t`
