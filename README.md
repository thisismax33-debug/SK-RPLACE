# Aura Mastering & Stem Sampler (VST3) — Quick Build Guide

This package contains the complete, ready-to-compile JUCE 8 C++ source code, CMake build script, and GitHub Actions workflow to build a Windows 64-bit `.vst3` plugin automatically in the cloud.

## Method 1: Build `.vst3` Automatically via GitHub Actions (No Visual Studio Needed!)
1. Create a new repository on GitHub (e.g. `Aura-Mastering-Sampler`).
2. Extract this ZIP and upload all files (including the hidden `.github/workflows/build-vst3.yml` folder) to the repository.
3. Go to the **Actions** tab on GitHub -> click **Build Aura VST3 (Windows)** -> click **Run workflow**.
4. Wait ~6–10 minutes for the build to turn green.
5. Download the **Aura-Mastering-Stem-Sampler-VST3-Win64** artifact zip from the workflow run.
6. Copy `Aura Mastering & Stem Sampler.vst3` into:
   `C:\Program Files\Common Files\VST3\`
7. Open FL Studio / Ableton Live -> Scan Plugins -> Load **Aura Mastering & Stem Sampler**!

## Method 2: Local Windows Build (CMake + Visual Studio 2022)
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
```
Output VST3 will appear in:
`build/AuraMasteringSampler_artefacts/Release/VST3/Aura Mastering & Stem Sampler.vst3`
