# Noise Pollution 1.0.0

Noise Pollution is a Windows x64 VST3 bass instrument by polS Software. Play it with a MIDI track, piano roll, or controller.

## Install

1. Download `Noise Pollution.vst3` from the release assets.
2. Copy it to `C:\Program Files\Common Files\VST3`. If upgrading an existing bundle install, replace the old bundle so the DAW sees one copy.
3. Rescan VST3 instruments in your DAW and load Noise Pollution on an instrument track.

## Play and edit

Hover over any knob, slider, or parameter menu to see what it does. Right-click a knob to jump to its related Advanced section. Controls that do not apply to the active engine or source are dimmed. The Simple tab has the preset browser, engine selector, waveform, four quick FX switches and five main controls. TRANSIENT adds attack character, SUB controls the dedicated sub, DRIVE changes distortion, TONE controls brightness and LENGTH scales decay and release. Glide applies between overlapping notes in Mono and Legato. Advanced is one scrolling page with source, layer, envelope, filter, LFO, voice and effect controls. Click Advanced again to return to Simple. More FX jumps to Effects, where Chorus, Flanger, Reverb and Delay start at 0 (off). Analog, Wavetable, FM and Hybrid each have a visible subsection in Sources and Layers. Wavetable controls sit beside the preview. Shape and Modulation has an animated ADSR graph. Below Shape and Modulation, the LFO Routes section holds up to 16 independent routes. Factory and older project LFOs appear in the same list and retain their original note-synced movement. Click + to add a row and drag its target button onto a knob or slider. Set Rate, Depth, Shape, and Direction on the row. Bipolar sweeps around the base value, Positive above it, and Negative below it. Click - to remove the last row. Existing assignments appear automatically. Routes can share a target and their modulation adds together. Play a note to see a moving dot on each active target. The routes can modulate all continuous sound controls, while selectors such as Engine and waveform stay manually controlled. Chorus and Flanger show their delay sweep on their effect controls. The original control value remains editable and is shown separately.

| Engine | Starting point |
| --- | --- |
| 808 | Trap, Drill, Pluggnb |
| Analog | West Coast, Deep House, Tech House, Acid |
| Wavetable | Bass House, Neuro |
| FM | Log, UKG |
| Hybrid | Rage, Reese, Hyperpop |

Click the current preset name to browse Hip Hop, Pop or Electronic. The 51 genre presets include Lofi Sub and Lofi Bass Guitar under Hip Hop. Factory presets start at 0 semitones and track incoming MIDI at concert pitch. For a bass-register C at about 65.4 Hz, play MIDI note 36 (C3 in FL Studio). Pitch is adjustable from -48 to +48 semitones. City Pop uses a plucked electric bass voice and Country Pop uses a plucked acoustic bass voice. Settings offers NightShot, X-Ray and Blood themes, and the last theme you select becomes the default for new instances. Existing projects recall their saved instance theme. New instances start on Init with Transient, Sub, Tone and Length at zero. Init is first in the preset menu. The preset arrows follow the menu order, including saved User presets. Save Preset writes to Documents / Noise Pollution / Presets, and saved files appear under User below Electronic. Use Load Preset to open a file from elsewhere. Shift-click a preset to load it while keeping the preset browser open. Enable Lock beside Pitch to retain the current transpose while browsing presets. Use the + and - buttons beside Pitch to move one octave, or double-click Pitch to reset it to 0 semitones.

Osc A and Osc B each have their own waveform, detune, pulse width and phase. Choose Classic, Hollow, Glass, Growl or Imported in the Wavetable menu. The highlighted curve follows Table Position and Phase Warp. To import a wavetable, use a WAV with complete 2048-sample frames. Imported wavetables are embedded in project state. Old Sample engine patches open with the 808 engine, and old Hybrid patches use FM in place of a sample layer. Export WAV lets you choose a MIDI root note, held note length, tail length, and silence trimming. It renders stereo 24-bit WAV at 44.1 kHz.

Advanced includes an editable pitch-drop envelope, Sub Leveling, and Mono Below. Fingered and Always glide apply in Mono and Legato, and Fixed Rate uses Glide milliseconds per octave. LFO routes can use Hz or a beat division at the DAW tempo. WAV export uses the last reported DAW tempo or 120 BPM when no tempo is available.

## Build from source

Requires CMake 3.22+, Visual Studio 2022 with Desktop development with C++, and JUCE 8. The default configuration fetches JUCE 8.0.12. To use a local checkout, add `-DJUCE_DIR=C:/path/to/JUCE` to the configure command.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target NoisePollution_VST3
```

The compiled bundle is under `build/NoisePollution_artefacts/Release/VST3/`.

## Third-party code

The project uses JUCE and the VST3 SDK shipped with it. See the license files in your JUCE checkout and the corresponding upstream terms. The project source and factory patches are included in the release.


