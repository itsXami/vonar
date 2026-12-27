# Vonar

A wavetable synthesizer plugin (VST3) with a clear interface, live graphs of everything that shapes the sound, and a
library of **327 presets**: basses, leads, guitars, plucks, keys, bells and mallets, pads, strings, brass, woodwinds,
arps, drums (kicks, snares, claps, hi-hats and shakers for house and hip-hop) and effects – from gentle to hard-hitting,
in five moods (Soft, Medium, Sad, Dark, Aggressive).
Main target: **Windows x64 and FL Studio**. Free and open source (AGPLv3), no registration.

![The Vonar interface – Synth page](docs/ui-snapshot.png)

See also the [LFO editor](docs/ui-lfo.png) and the [Mod](docs/ui-modulation.png) and [Effects](docs/ui-effects.png) pages.

## Download

Get the latest version from the [**Releases**](https://github.com/itsXami/vonar/releases/latest) page
(*Assets* section):

- **`Vonar-<version>-Setup.exe`** – installer with a setup wizard (recommended),
- **`Vonar-<version>-Windows-x64.zip`** – the same plugin without an installer.

## Features

- **Engine:** 16 voices, Poly / Mono / Legato modes, glide.
- **Oscillators A and B:** 40 wavetables generated in code (analog, supersaw, PWM, organ, vocal/formant, metallic, FM,
  gritty, strings, piano, reed, glass), smooth position morphing, anti-aliasing mipmaps,
  octave / semitone / fine tune / level / pan, unison up to 8 voices (Detune and Spread).
- **Warp per oscillator:** Sync, Bend, Squeeze, Mirror, Quantize, and FM and RM from the other oscillator (with a
  modulatable Amount).
- **String oscillator:** a plucked-string model (Karplus-Strong) excited by the wavetable shape – guitars, harps,
  plucks; shared Decay and Tone knobs.
- **Sub** (sine/triangle, one octave below Osc A) and **noise**.
- **Per-voice filter:** LP12, LP24, HP, BP, Notch, Ladder (acid-style resonance), Formant (A-E-I-O-U vowel morphing,
  talkbox-style sounds), Comb+ and Comb− (metallic resonances); Cutoff, Resonance, Drive, Key Track, Env Amount.
- **Envelopes:** Amp ADSR, Filter ADSR, Mod Env (a free envelope for any target), Pitch Env (Amount, Decay) for 808s
  and pitch drops.
- **2 LFOs** (sine, triangle, saw, square, S&H, or a **shape you draw**; tempo sync, Rate up to 100 Hz, Depth, Retrigger,
  Once).
- **Drag an LFO onto a knob** to connect them; the knob shows how far it is moved and where it is now.
- **Modulation matrix:** 12 slots (source, target, amount), also picked from lists; sources include the LFOs, envelopes,
  Velocity, Mod Wheel, Aftertouch, Key Track, Random (a new value for every note) and the macros.
- **4 macros** with labels saved in the preset.
- **Favourite presets** with their own list.
- **Arpeggiator:** Up, Down, UpDown, Random; rate, octaves, gate.
- **Ten effects in any order, each with an on/off switch:** Distortion (Soft, Tube, Hard, Fold, Bitcrush;
  4× oversampling, Keep Low), Chorus, Phaser, Flanger, Filter (LP / HP / BP / Notch), EQ (3 bands), Pump
  (tempo-synced ducking), Delay (stereo / ping-pong, sync), Reverb (with Low Cut / High Cut tone), Compressor
  (Squash – 3-band on a single knob – plus threshold, ratio, attack, release, gain). Output Gain and a limiter at the end.
- **Interface:** a 1240×800 window (scalable 75–200 %) that looks like a piece of hardware, with three pages: Synth, Mod
  and Effects. The Synth page shows the oscillators with wavetable previews, the filter with its curve, the envelopes
  with a graph, both LFOs, voice and arpeggiator at once. Macros, the output with a level meter, and an oscilloscope
  are always visible at the bottom. The colour of a knob tells what it belongs to.
- **Low CPU use:** effects go to sleep when nothing is playing.

## Installing in FL Studio (Windows x64)

1. Download **`Vonar-<version>-Setup.exe`** from the
   [**Releases**](https://github.com/itsXami/vonar/releases/latest) page. Windows may show a SmartScreen warning
   because the installer is not signed with a paid certificate: click **More info → Run anyway**.
2. Run the installer and follow the wizard: licence → install → finish. The plugin goes to
   `C:\Program Files\Common Files\VST3\Vonar.vst3`; uninstall it from **Settings → Apps**.
   Without the installer: download `Vonar-<version>-Windows-x64.zip` from the same page and copy the whole
   `Vonar.vst3` folder to the same place.
3. In FL Studio open **Options → Manage plugins** and click **Find installed plugins**.
   Vonar appears under **Generators** (vendor: *Vonar*). Tick the star to show it in the instrument menu.
4. Add the instrument: in the **Channel Rack** click **+** and choose **Vonar**.
5. Pick presets in the top bar of the Vonar window (not in FL Studio's preset menu – the plugin exposes a single
   "program" to the host). The plugin state, including the preset name and macro labels, is saved in your
   FL Studio project.

Notes:
- **Vonar was called VOLT during development.** The installer removes the old `VOLT.vst3` so FL Studio does not
  list the plugin twice; the plugin's internal ID is unchanged, so projects made with VOLT still open. User presets
  from `%APPDATA%\VOLT\Presets` are copied to `%APPDATA%\Vonar\Presets` on first launch.
- The plugin is 64-bit (x64). There is no ARM64 build.
- Pump, the arpeggiator, synced LFOs and Delay follow FL Studio's tempo. When the transport is stopped they use the
  project tempo and their own clock; during playback they lock to the bar position.

## Quick guide

**Knobs**
- drag up/down (or right/left) to change the value, hold **Shift** for fine adjustment,
- **double-click** restores the default value, the mouse wheel works too,
- the name and the **current value are always below the knob**; double-click the value to type one, right-click for more.

**Colours** show what a knob belongs to: teal – oscillators; orange – filter; green – envelopes; violet – LFOs; yellow –
macros. A **yellow dot beside a name** means a macro moves that knob.

**Window layout:** at the top the Vonar logo (click it for program and licence information), the window size, the preset
display and the page keys; the macros and the output are always at the bottom.
1. **Presets:** click the preset display to open the list: categories on the left, search (name, tags, description, mood),
   moods (Soft, Medium, Sad, Dark, Aggressive) and tags at the top. A click loads a preset and leaves the list open.
   A click on a **star** adds a sound to the Favourites, at the top of the list. The `<` `>` keys go to the previous /
   next preset of the chosen list. **Save** stores a user preset. The small **100 %** beside the logo changes the size of
   the window (you can also drag the corner).
2. **Synth:** Osc A and Osc B (each with an **On/Off** switch; wavetable, the current shape drawn as one line, a large Position knob, Warp – click its name to
   choose the mode –, Level, Pan, Unison, Octave, Semi, Fine, and the **String** key for a plucked string), Filter (type,
   curve, a large Cutoff knob, Resonance, Drive, Env amount, Keytrack, Vowel), Envelopes (the Amp / Filter / Mod / Pitch
   keys choose which one the graph and the faders show), and a strip below: LFO 1 and LFO 2 (each with an
   **On/Off** switch; the shape list also has note lengths, retrigger and once), Unison, Sub (with its shape) and Noise, String, Voice (Glide, **Bend**: the pitch-bend range in
   semitones), Arp. The small display on the right has Poly / Mono / Legato and the arpeggiator: on / off, direction, rate.
   - **Moving a knob with an LFO:** drag the violet dot beside *LFO 1* or *LFO 2* onto a knob. The knobs that can be moved
     get a ring. For the effects, hold the dot over the **Effects** key for a moment. The small dial that appears beside
     the knob sets how much: drag it up or down, right-click it to remove the connection.
   - **Drawing an LFO:** click its display. Click to add a point, drag to move it, double-click to remove it; the small
     dots bend the line. Points stop at the **Grid** (hold **Shift** to place them anywhere). Six shapes to start from, Undo
     and Redo. **Once** plays the shape one time per note.
3. **Mod:** LFO 1 and LFO 2 with large knobs, Sync and Retrigger, the Mod envelope, and 12 connections: source → target
   with an amount from −100 to +100 %.
4. **Effects:** the display shows the graph of the chosen effect and below it all ten in the order of the sound. A click
   chooses an effect, its lamp switches it on or off, dragging sideways changes the order; the knobs below belong to the
   chosen effect, and turning one switches the effect on. The **EQ, Filter, Reverb and Compressor** graphs have points you
   can drag: EQ – band frequency and gain (mouse wheel on the middle band: Q), Filter – Cutoff and Resonance,
   Reverb – Low cut and High cut, Compressor – threshold (up/down: ratio). Double-click a point to reset it.
   **Low end: clean** on Distortion distorts only the range above about 160 Hz.
5. **Macros:** below each knob are its name (double-click to rename), what it moves, and its value.

**User presets** are saved as JSON files in `%APPDATA%\Vonar\Presets` (on Linux `~/.config/Vonar/Presets`). You can
copy them between computers; afterwards choose *Look for new files* in the preset list. The favourites are kept in
`%APPDATA%\Vonar\Favourites.txt`, so they stay after an update.

**MIDI controllers:** pitch bend (set the range with the **Bend** knob on the Synth page, 0–24 semitones, default 2), sustain
pedal (CC64, also works with the arpeggiator), Mod Wheel and Aftertouch (as modulation sources), and
All Notes/Sound Off.

Preset categories: Bass, Lead, Guitar, Pluck, Keys, Bell, Pad, Strings, Brass, Woodwind, Arp, Drums, FX. Every preset
has a mood (the row above the list). Drums are tuned to C3; other keys change their pitch. The preset list is sorted by category,
then alphabetically; pick a style (e.g. "Industrial", "House", "Cinematic", "Lo-Fi") in the tag list.

## Testing

**Checked automatically in CI (GitHub Actions, on every push):**
- builds on **Linux** (VST3, Standalone, tests, renderer) and **Windows x64** (VST3, MSVC, installer),
- the **installer**, run on Windows: updating version 1.0.0, keeping the user's presets, and uninstalling,
- **DSP and plugin unit tests** (`tests/`): wavetable mipmap bandwidth, aliasing of high notes (< −50 dB),
  slopes and stability of every filter type at maximum resonance and drive, envelope times, the 16-voice limit,
  Mono/Legato, arpeggiator patterns and timing, every distortion type, the effects rack (order, EQ, filter,
  compressor, reverb tone), Pump, Delay, reverb decay, Squash, limiter ceiling, macros and the modulation matrix,
  drawn LFO shapes, connections made by dragging, favourites, random-parameter fuzzing (no NaN/Inf), worst-case performance, saving/loading session state, saving and loading
  user presets, migration of older presets and projects, and validity of every factory preset,
- **offline render of every factory preset** (`VOLT_Render`): fails on silence, NaN/Inf, peaks above 0 dBFS, large DC,
  tails that never decay, excessive limiting or inconsistent loudness,
- **pluginval** (strictness 5) on Linux and Windows, including opening the editor, saving/loading state and
  parameter automation.

**Checked by hand:** listening to every preset, and loading, saving projects and using the interface in FL Studio
on Windows.

## Building from source

Requirements: CMake ≥ 3.22, a C++20 compiler (Visual Studio 2022 on Windows, GCC/Clang on Linux), Git.
JUCE 8.0.15 is downloaded automatically (CMake FetchContent).

Windows:

```bash
cmake -S . -B build -A x64 -DVOLT_BUILD_TOOLS=OFF
```

```bash
cmake --build build --config Release --target VOLT_VST3
```

Result: `build/VOLT_artefacts/Release/VST3/Vonar.vst3`.

Linux (Ubuntu 24.04), with tests and the preset renderer:

```bash
sudo apt-get install -y ninja-build libasound2-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev libxext-dev libxrender-dev libfreetype-dev libfontconfig1-dev xvfb
```

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

```bash
xvfb-run -a ctest --test-dir build --output-on-failure
```

```bash
./build/VOLT_Render_artefacts/Release/VOLT_Render --out render-out
```

The internal build targets are still called `VOLT_*` (the project's working name); this does not affect the plugin.
Factory presets are generated by scripts in `tools/presets/`.

## Project documentation

- [`CONTRIBUTING.md`](CONTRIBUTING.md) – how to submit your own presets (in English).

The project notes are written in Polish:

- [`docs/PRESETS.md`](docs/PRESETS.md) – preset list, categories, tags, macros.
- [`docs/DECISIONS.md`](docs/DECISIONS.md) – design decisions and their reasons.
- [`docs/PROGRESS.md`](docs/PROGRESS.md) – development log.

## Licence

Vonar is free software under the **GNU Affero General Public License, version 3** (AGPLv3) – full text in
[`LICENSE`](LICENSE). The plugin is free and needs no registration. You may use it (also commercially, in your
music), copy, modify and distribute it under the AGPLv3; modified versions must stay under the same licence and make
their source code available. **The music and sounds you make with Vonar are yours** – the licence does not cover them.

- **The name "Vonar" and the logo are not covered by the licence.** Distribute modified versions under a different
  name and logo so they cannot be mistaken for the original.
- **Contributions:** for now only presets are accepted, no code changes – see [`CONTRIBUTING.md`](CONTRIBUTING.md).
- The software comes with no warranty (sections 15 and 16 of the licence).

Copyright © 2026 Xami.

## Third-party components

- **JUCE 8** (audio framework, Raw Material Software Limited) – used under the AGPLv3, compatible with Vonar's licence.
  JUCE includes Steinberg's VST3 SDK (MIT licence). VST is a trademark of Steinberg Media Technologies GmbH.
- Interface font **Barlow** – SIL Open Font License 1.1 (`resources/fonts/OFL-Barlow.txt`).
- The front plate and the knobs in `resources/skin/` are our own 3D model, rendered with Blender (`tools/skin/`).
- All wavetables, presets and artwork were made for this project (the wavetables are generated in code). No code,
  tables, presets or artwork from other synthesizers were used.
- Presets describe only the character of the sound; they contain no names of artists, albums, songs or brands, and
  the project is not affiliated with any artist or instrument maker.

Full notices: [`installer/THIRD-PARTY-NOTICES.txt`](installer/THIRD-PARTY-NOTICES.txt).

## How Vonar was made

Vonar was designed, sound-checked and tested by **Xami**. The code and presets were developed with the help of
Claude (Anthropic's AI assistant), with every sound reviewed by ear before it made it into the library.
