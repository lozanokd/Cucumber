# Cucumber

**Cucumber** is a lozanokd VST3 instrument for FL Studio and other VST3 hosts. Drag one of ten cucumber ingredients into the blender to make a randomized preset. The original reference image supplied for the design is included in the interface.

## Features

- Ten categories: Pads, Synths, Leads, Arps, Bass, Plucks, Keys, Bells, Textures, and 808s.
- Native MIDI input with note-off handling and an ADSR release.
- Randomized oscillator, filter, envelope, detune, reverb, delay, distortion, chorus, and width settings.
- Play, regenerate, save, rename, reload, delete, and export preset controls.
- MIDI file export.
- GitHub Actions builds a Windows x64 VST3 ZIP on every push and release tag.

## Install in FL Studio

1. Download `Cucumber-VST3-Windows.zip` from the GitHub Actions artifact or a tagged release.
2. Extract the ZIP and run `Install Cucumber.bat`.
3. Allow the Windows prompt to install the plugin into `C:\Program Files\Common Files\VST3`.
4. In FL Studio, open **Options → Manage plugins** and run a scan if Cucumber is not listed yet.
5. Add **Cucumber** from the plugin picker.

You can also copy the included `Cucumber.vst3` folder into a VST3 directory already scanned by your DAW.

## Build from source

The GitHub Actions workflow uses Visual Studio, CMake, and JUCE 9.0.7. On Windows with those dependencies available:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target Cucumber_VST3
```

## Licensing

The Cucumber source is released under AGPL-3.0-or-later. JUCE is fetched from its official repository under its AGPLv3 option. If you distribute a modified plugin, distribute its corresponding source under the applicable AGPL terms. A commercial JUCE licence is a separate alternative; see JUCE's [licence](https://github.com/juce-framework/JUCE/blob/master/LICENSE.md).
