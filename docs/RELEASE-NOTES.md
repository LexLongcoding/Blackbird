**Blackbird** - a four-element vector synthesizer in the lineage of the Prophet VS, Yamaha SY22/TG33 and Korg Wavestation,
voiced for pads, with a JP-8000-style VA engine. Free and open source (AGPL-3.0-or-later).

## Downloads
- **Windows (64-bit):** `Blackbird-<version>-Windows-x64.zip` - VST3 + Standalone
- **Linux (x86-64):** `Blackbird-<version>-Linux-x86_64.tar.gz` - VST3 + Standalone
- **Manual:** `Blackbird-<version>-User-Manual.pdf` (also inside each download)

## New in 1.4.0
- **Dreamscapes: 50 new factory presets, 136 in all.** They're voiced **airy, dreamy, dark and lush**: 14 pads, 12 keys,
  12 basses and 12 leads.
- **Pads:** Glass Cathedral, Velvet Dusk, Nebula Drift, Frozen Lake, Deep Abyss, Angel Breath, Moonlit Strings, Lucid Dream,
  Black Velvet Choir, Aurora Veil, Submerged, Silk Horizon, Starfall Shimmer and Hollow Earth. Most have slow Drift LFOs
  moving the vector, so held chords keep changing. Nebula Drift and Starfall Shimmer also run a looping vector envelope.
- **Keys:** dreamy FM Rhodes, bells, felt piano, glass harp, Wurli, celesta, tape-warped keys, a dark organ and a music box.
- **Basses:** deep subs, a slow Reese, a ladder bass, FM and tape basses, and **Shadow Wobble**, a half-note wobble synced
  to your tempo (the mod wheel adds depth).
- **Leads:** airy whistle and flute, a theremin, a vocal lead that moves from "ah" to "oh", and saw, sync and supersaw leads.
- None of them needs a sample, and all of them are level-matched to the rest of the bank (`Tests/loudness.cpp`).
- The new presets come after the existing ones, so every earlier preset keeps its program number and existing projects
  load as before.

## 1.3.1
- **Your DAW's preset box and Blackbird's preset screen now stay in sync.** Picking a factory preset in Blackbird moves the
  host's preset (program) box to it, and the selection is saved with the project. Before, Cubase could show a different
  preset and load that one when the project was reopened, instead of the patch you'd saved.
- Projects saved with earlier versions now reopen with the patch Blackbird showed when you saved them.
- The host's preset list holds the factory presets. With one of your own presets (or Init) loaded, the host box keeps
  showing the last factory preset, but it no longer replaces your patch.

## 1.3.0
- **LFO tempo sync.** Each LFO has a **SYNC** button above its Rate knob. With SYNC on, the LFO follows the DAW tempo
  (the Arp Tempo knob in standalone) and the Rate knob becomes a note-value menu: 4 bars down to 1/32, with dotted and
  triplet values. While the DAW plays, a synced LFO follows the song position, so wobbles, gates and pumps stay locked to the bar.
- The genre presets that wobble, growl, gate, pump or screech now use synced LFOs, so they fit any tempo. The tempo is gone
  from their names: **Wobble Bass**, **Trance Gate Pad** and **Pumping Dubstep Pad**.
- Sync is off by default, so your own presets and saved projects sound exactly as before.
- Manual and screenshots updated.

## 1.2.0
- **70 new factory presets: ten more in every category** (Pad, Vector, Texture, Keys, Lead, Bass, Arp), 86 in all.
  They're voiced for **synthwave, retrowave, house, trance, techno, dubstep, drum & bass and witch house**.
- **Reese basses:** Classic Reese, Neuro Reese (the mod wheel opens the filter) and Liquid Reese, plus Neuro Vector Morph,
  which drags the vector between a Reese and FM metal.
- Also new: wobble and "yoi" growl basses (the mod wheel adds wobble), acid 303, Hoover, dub siren, trance gate and pumping pads,
  DX electric piano, deep house and dub techno chords, and witch house choirs, drones and a haunted music box.
- **No samples needed:** none of the new presets uses the Sample engine. The preset test now fails if a preset
  needs a sample without saying so in its name.
- **Level-matched:** every new preset is played in its role (bass line, melody, stabs or held chord) and matched to the
  loudness of the original bank (`Tests/loudness.cpp`).
- The original 16 presets are unchanged and keep their program numbers, so existing projects load as before.

## 1.1.1
- Manual and README screenshots updated to show the new chorus ON switch and the delay SYNC button.
  No sound or plugin changes from 1.1.0.

## 1.1.0
- **Chorus on/off switch** in the Chorus section header, like Delay and Reverb. It fades over ~15 ms so switching
  never clicks. It's on by default, so your saved sessions and presets sound exactly as before.
- **Delay SYNC button** now sits right above the delay's time control (it used to be a small light in the header).
  - **SYNC on:** pick a note value (1/16 to 1 bar); the delay follows your DAW's tempo (the Arp Tempo knob in standalone).
  - **SYNC off:** a free **Time** knob (10 ms - 2 s) takes its place. Sweep it while the repeats ring for
    Parasites-style tape-speed pitch warping.
- The delay's display shows the tempo it's following (`DAW` or `INT`), or `FREE` and the time in ms.
- Tooltips on the delay's SYNC button, Time knob and note-value menu.
- Manual updated.

## 1.0.0 - first release
- **Four vector elements (A-D)**, each with an engine dropdown: **Supersaw** (JP-8000 style), **VA Classic**,
  **FM** (2-op with feedback and attack "bite"), **Wavetable** (8 morphing banks), **Vocal** (formant choir) and
  **Sample** (load or drag in your own sound, with crossfaded loop and ping-pong).
- **Vector pad** with the VS / Wavestation diamond, equal-power mixing and a **5-point vector envelope**
  (Off / Loop / Back+Forth) whose points you drag right on the pad.
- **JP-style multimode filter** (LP24 ladder, LP12, BP, HP) with drive and its own envelope.
- **16-voice poly or mono** with legato and glide; **arpeggiator** with on/off, 5 modes, 1-4 octaves, gate and hold,
  synced to the host.
- **Effects:** JP-style chorus, an **analog delay** inspired by the Parasites (Warps) orange mode - tape-speed pitch glide,
  darker repeats at longer times, saturated feedback that can self-oscillate, wow & flutter - and a lush modulated reverb.
- **MIDI learn** on every control (right-click, or LEARN mode), saved globally.
- **User presets** (save / load / share `.bbpreset` files) and **16 factory presets**, mostly pads.
- **PDF user manual** covering every control.
