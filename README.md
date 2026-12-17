# Blackbird

**A four-element vector synthesizer** in the lineage of the Sequential Prophet VS, the Yamaha SY22/TG33 and the Korg
Wavestation, voiced for pads, with a JP-8000-style VA engine. VST3 and Standalone for Windows and Linux.
Free and open source (AGPL-3.0-or-later).

![Blackbird](docs/images/full_pad.png)

**[Download the latest release](https://github.com/LexLongcoding/Blackbird/releases/latest)** ·
**[User manual (PDF)](docs/Blackbird-User-Manual.pdf)**

## Getting builds

**From GitHub (no compiler needed).** Every push runs the **Build Blackbird** workflow on GitHub's Windows and Linux
machines (about 10 minutes). Open the **Actions** tab, pick the latest run and download **Blackbird-Windows** or
**Blackbird-Linux** from *Artifacts*. To publish a release, use **Actions → Build Blackbird → Run workflow**, type a
version such as `v1.0.0` in *Release version*, and run it. Pushing a `v*` tag does the same. The release gets the
Windows zip, the Linux tarball and the PDF manual.

**Build it yourself.** You need CMake 3.22+ and a C++17 compiler (Visual Studio 2022 on Windows, GCC/Clang on Linux).
JUCE 8.0.4 is downloaded automatically.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release        # add -DJUCE_DIR=/path/to/JUCE to use a local copy
cmake --build build --config Release
```

On Linux, install the JUCE dependencies first (the same list the workflow uses):
`libasound2-dev libjack-jackd2-dev libfreetype6-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev`.

## The instrument

**Four elements (A-D).** Each has an engine dropdown, four engine controls, Level, Pan, Coarse, Fine and its own
envelope, like the SY/TG elements.

| Engine | P1 | P2 | P3 | P4 |
|---|---|---|---|---|
| Supersaw (JP-8000 style) | Detune | Mix | Spread | Sub |
| VA Classic | Shape (saw > pulse > tri) | Pulse width | Sub | Dual |
| FM (2-op + feedback) | Ratio | Index | Feedback | Bite |
| Wavetable (8 banks) | Bank | Position | Warp | Unison |
| Vocal (formants) | Vowel A-E-I-O-U | Formant | Breath | Ensemble |
| Sample | Start | Loop start | Loop end | One-shot / Loop / Ping-pong |

**The vector.** A Prophet VS / Wavestation diamond (A left, B top, C right, D bottom) with equal-power mixing. Drag
the pad, MIDI-learn its X and Y, or let the **5-point vector envelope** (Off / Loop / Back+Forth) move it. You can drag
the envelope's points directly on the pad. LFOs and the mod wheel can move the vector too. The glowing diamond
shows what you're actually hearing.

**Samples.** Set an element to *Sample* and click **LOAD**, or just drag an audio file onto the element's panel.

**Voice.** JP-style multimode filter (LP24 ladder, LP12, BP, HP) with drive and its own envelope, an amp envelope,
16-voice poly or **MONO** with legato and glide, two LFOs (including a smooth random *Drift* shape), each free in Hz or
**synced to the tempo** (4 bars to 1/32, dotted and triplet, locked to the bar while the DAW plays), and an
**arpeggiator** with an on/off switch, 5 modes, 1-4 octaves, gate and hold, synced to the host.

**Effects.** A JP-style chorus, then an **Analog Delay** inspired by the analog (orange) mode of the
[Parasites](https://mqtthiqs.github.io/parasites/) firmware for Warps. Changing its time bends the pitch like a tape,
longer times sound darker, and the repeats are filtered and saturated. It has wow and flutter, and feedback above 100%
self-oscillates without running away. Last comes a lush modulated FDN **Reverb**. Chorus, Delay and Reverb each have
their own section and on/off switch.

The delay's **SYNC** button sits right above its time control. With SYNC on, the delay follows the DAW tempo (or the Arp
Tempo knob in the standalone app) and you pick a note value from the menu. With SYNC off, a free **Time** knob
(10 ms - 2 s) takes its place: sweep it while the repeats ring for Parasites-style tape-speed pitch warping. The delay's
display shows the note value and the tempo it's following (`DAW` or `INT`), or `FREE` and the time in ms.

<p align="center"><img src="docs/images/vector_env.png" width="420" alt="Vector envelope"></p>

## MIDI learn

Right-click any knob, switch, dropdown or the vector pad and choose **MIDI Learn**, then move a controller. Or turn
on **LEARN** in the top bar and click controls one after another. Assigned CCs show as magenta badges. Assignments are
global, so they stay put when you change presets.

## Presets

Click the preset screen to browse, use `<` and `>` to step through, and **SAVE** to store your own. User presets are
plain XML (`.bbpreset`) in `Documents/Blackbird/Presets`. Factory presets are also the host's program list, and
the host's preset box follows the one picked in Blackbird (and is saved with the project), so the two always agree.

There are **136 factory presets** in seven categories. The original 16 are mostly pads. Version 1.2 added **ten to every
category**, voiced for synthwave, retrowave, house, trance, techno, dubstep, drum & bass and witch house. Version 1.4
added the **Dreamscapes** bank: **50 airy, dreamy, dark and lush** pads, keys, basses and leads. None of them needs a
sample (only *Sample Morph (load D)* waits for you to load one), and all of them are level-matched.

| Category | New in 1.2 |
|---|---|
| Bass | Classic Reese, Neuro Reese, Liquid Reese, Outrun Rolling Bass, Organ House Bass, Acid 303 Bass, Psy Rolling Bass, Wobble Bass, Yoi Growl Bass, Drag 808 Sub |
| Lead | Sunset Sync Lead, Darksynth Saw Lead, Uplifting Supersaw Lead, Goa FM Lead, Rave Hoover, Peak Time Acid Lead, Dub Siren, Melodic Dubstep Lead, Jump Up Screech, Slowed Ghost Lead |
| Pad | Night Drive Juno Pad, VHS String Machine, Midnight Choir, Rainy Neon Pad, French Filter Pad, Euphoric Trance Pad, Trance Gate Pad, Detroit Strings, Pumping Dubstep Pad, Liquid DnB Pad |
| Keys | DX Electric Piano, Miami Bell Keys, Tape Warp Keys, Deep House Chord, Organ Stab, Piano House Keys, Dub Techno Chord, Rave Chord Stab, Atmospheric Bells, Funeral Organ |
| Arp | Chrome Arp, Grid Runner Arp, Hands Up Arp, Trance Pluck Arp, Warehouse Arp, Minimal Blip Arp, Deep House Pluck Arp, Liquid Roller Arp, Laser Zap Arp, Witching Hour Arp |
| Vector | Outrun Wave Sequence, Neon Vector Pad, Cyber Vector Brass, House Vox Morph, Trance Vector Sweep, Techno Vector Sequence, Formant Wobble Vector, Neuro Vector Morph, Coven Choir, Hex Vector Drift |
| Texture | Dystopia Drone, Berlin Drone, Rumble Sub, Neon Rain FX, Filter Sweep Riser, Breakdown Shimmer, Tearout Screech FX, Jungle Atmosphere, Haunted Music Box, Occult Drone |

| Category | New in 1.4 (Dreamscapes) |
|---|---|
| Pad | Glass Cathedral, Velvet Dusk, Nebula Drift, Frozen Lake, Deep Abyss, Angel Breath, Moonlit Strings, Lucid Dream, Black Velvet Choir, Aurora Veil, Submerged, Silk Horizon, Starfall Shimmer, Hollow Earth |
| Keys | Dream Rhodes, Lullaby Bells, Dark Felt Piano, Glass Harp, Midnight Wurli, Celestial Celesta, Hazy Tape Keys, Shadow Organ, Underwater Keys, Ether Mallets, Velvet Poly Keys, Frosted Music Box |
| Bass | Deep Velvet Sub, Dark Matter Reese, Dreamy Ladder Bass, Midnight Pluck Bass, Lush Analog Bass, Abyss Drone Bass, Smoky FM Bass, Warm Tape Bass, Shadow Wobble, Velvet Sync Bass, Nocturne Pulse Bass, Ghost Vox Bass |
| Lead | Airy Whistle, Dream Sync Lead, Dark Saw Lead, Lush Supersaw Lead, Ethereal Vox Lead, Nightfall Square, Glass Flute, Phantom Theremin, Lucid FM Lead, Velvet Mono Lead, Starlight Lead, Shadow Hoover Lead |

The wobble, growl, gate, pump and screech presets use tempo-synced LFOs, so they follow your song's tempo. On the wobble
and growl presets the mod wheel adds depth.

## Offline engine test

The DSP in `Source/core/` is plain C++ with no JUCE dependency. The workflow renders every factory preset and fails the
build on silence, clipping or NaNs:

```bash
c++ -std=c++17 -O2 Tests/presets.cpp Source/FactoryPresets.cpp Source/core/*.cpp -o preset_test && ./preset_test
```

It also fails if a preset needs a sample without saying so in its name. `Tests/loudness.cpp` plays every preset in its
role (bass line, melody, stabs or a held chord), measures K-weighted loudness and prints the Master setting that matches
it to the rest of the bank (`./loudness table` prints the table used in `FactoryPresets.cpp`).

`Tests/render.cpp` renders every engine, the vector envelope, the arp, the filter modes and the delay's
self-oscillation to WAV files for listening.

## The manual

`docs/Blackbird-User-Manual.pdf` is generated, not hand-written. `docs/manual/make_manual.py` builds it with Python
and reportlab (`pip install reportlab pillow`). It reads every control's range and default from `Source/core/Params.cpp`
and the preset list from `Source/FactoryPresets.cpp`, so re-run it after changing parameters:

```bash
python3 docs/manual/make_manual.py
```

## Code layout

| Path | What's there |
|---|---|
| `Source/core/` | The synth engine: parameter table, engines, vector, filter, envelopes, arp, effects |
| `Source/PluginProcessor.*` | Parameters, MIDI learn, presets, samples, state |
| `Source/PluginEditor.*`, `Source/ui/` | The interface |
| `Source/FactoryPresets.cpp` | Factory presets |
| `docs/` | Manual, its generator, screenshots, release notes |

All parameters come from one table in `Source/core/Params.cpp`. A parameter added there shows up in the host, presets,
MIDI learn and the manual automatically.

## License

Blackbird is free software under the **GNU Affero General Public License v3.0 or later** (see `LICENSE`). It uses
JUCE under the AGPLv3. See `THIRD-PARTY-NOTICES.md` for details. Prophet VS, SY22, TG33, Wavestation, JP-8000, Warps and
Parasites are named only to describe the instruments that inspired Blackbird; it is not affiliated with their makers.
