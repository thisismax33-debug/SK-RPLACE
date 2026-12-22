# Aura Mastering & Stem Sampler — Complete VST3 Design & DSP Blueprint

## 1. Plugin Concept & Signal Flow
`Aura Mastering & Stem Sampler` is a dark-mode VST3 plugin designed to load a reference **Sample Track**, isolate either **Vocals** or **Instruments**, inspect side-by-side differences against your **Original Track**, and transfer / fine-tune the complete mastering chain onto your original audio.

```
[Sample Track WAV/MP3/FLAC] ---> [Analyzer: Waveform + 64-Band FFT + RMS + Stereo Width]
                                                |
                                                v (Auto-Match Delta Calculation)
[Original Track Live Audio] ---> [Stem Isolation] ---> [Auto-Tune] ---> [3-Band EQ]
                            ---> [Compressor] ---> [Stereo/Ping-Pong Delay]
                            ---> [Reverb] ---> [Stereo Width] ---> [Output Gain]
```

## 2. Interface Layout (3 Tabs + 6 Mastering Modules)
- **Header Bar**: Master Preset Selector (`Modern Pop`, `Telugu Melody Vocal`, `Acoustic Warmth`, `Club Punch`, `Clean Reset`), `Load Sample`, `Play Sample`, `Auto-Match`, and `Bypass`.
- **Tab 1 — Sampler**: Drag-and-drop waveform viewer + audition toggle + Stem Isolation controls (`Isolate Vocals %`, `Isolate Instruments %`).
- **Tab 2 — Original Track**: Real-time incoming DAW waveform view.
- **Tab 3 — Comparison**: Side-by-side Original Track vs. Sample Track live 64-band FFT spectrum, RMS (dB), and Stereo Width (%) comparison. Clicking **Auto-Match** calculates spectral & loudness differences and automatically adjusts EQ, Compression, and Stereo Width on your Original Track.

## 3. Custom Presets Included in Every Module
| Module | Built-in Custom Presets |
| :--- | :--- |
| **1) EQ** | Flat, Melody Vocal, High-Pass Air, Modern Pop, Hip-Hop Warm, Acoustic Clarity |
| **2) Compression** | Smooth, Vocal Control, Master Glue, Punchy Beat, Gentle Limit |
| **3) Delay** | Echo, Vocal Slapback, Ping-Pong Wide, Analog Tape, Ambient Dotted 1/8 |
| **4) Reverb** | Hall, Lush Vocal Plate, Warm Room, Cinema Space, Tight Studio |
| **5) Stereo Imaging** | Natural, Wide, Ultra Wide, Focused Vocal, Mono Check |
| **6) Auto-Tune** | Off, Vocal Natural, Melody Soft, Modern Pop, Hard Tune |

## 4. Stem Isolation Note & AI Upgrade Path
- **Included Ready-to-Compile DSP**: Uses real-time Mid-Side decomposition paired with a 180 Hz – 4.8 kHz vocal focus filter so the plugin compiles cleanly with zero external model dependencies and runs with low CPU in real time.
- **Optional Studio AI Stem Separation Upgrade**: For commercial-grade separation (e.g., separating dense Bollywood/Telugu studio mixes cleanly), integrate `onnxruntime` + a Demucs v4 (`htdemucs.onnx`) offline worker thread in `loadSampleFile()` so the loaded reference sample splits into true vocal and instrumental stems on drop.
