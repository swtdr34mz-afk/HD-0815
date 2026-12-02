# HD-0815

A 4-voice drum and drone synthesizer in the spirit of the Erica Synths **Pērkons HD-01**, with a panel of its own, as a **VST3** for Windows, the Mac and Linux, an **AU** for the Mac, an **LV2** for Linux and a **standalone
app**. By **swtdr34mz**.

Unofficial and independent: not made, endorsed or supported by Erica Synths, and not affiliated with it. Its own engines, wavetables, hat samples, kits and
patterns.

![HD-0815](docs/panel.png)

## Download

[Releases](https://github.com/swtdr34mz-afk/HD-0815/releases/latest): `HD-0815-<version>-Windows.zip` (the VST3),
`HD-0815-<version>-macOS.pkg` (the installer: VST3, AU and app), `HD-0815-<version>-Linux.tar.gz` (VST3, LV2, app).

**Windows:** the folder `HD-0815.vst3` into `C:\Program Files\Common Files\VST3\`.
**Mac:** double-click the `.pkg` (the first time: System Settings -> Privacy & Security -> Open Anyway).
**Linux:** the `.vst3` into `~/.vst3/`, the `.lv2` into `~/.lv2/`.

Join the Discord for bugs and wishes. Support: [ko-fi.com/swtdr34mz](https://ko-fi.com/swtdr34mz)

## The lanes

Four lanes, one a voice - **THUNDER, RUMBLE, CRACK, HISS** - each from its name and engine window over its switches
and eight knobs to its sixteen step keys and its TAP key. Switches: **ENGINE** (1-3), **FLAVOR** (A-C), **FILTER**
(LP / BP / HP). Knobs: **PITCH, DECAY, SHAPE A, SHAPE B, TONE, DIRT, ECHO, LEVEL**. A digital engine, then a multimode
filter with a little saturation, then the dirt (DIRT is its dry/wet: fully left bypassed, fully right everything
through it at its hardest). **DECAY fully right: the voice drones** - it sounds without being triggered. The window
shows the engine and what SHAPE A / SHAPE B do there.

| Lane | ENGINE 1 | ENGINE 2 | ENGINE 3 |
|---|---|---|---|
| 1 THUNDER (kicks) | FOLDER - clean / noise / pulse transient; A pitch env, B fold | WAVES - 3 tables; A pitch env, B surf | BOOM - pure / FM / growl; A pitch env, B tone |
| 2 RUMBLE (drums, toms, synth) | FOLDER | WAVES | FM - sine / tri / square; A pitch env, B mod freq |
| 3 CRACK (snares, claps, toms) | SNAP - bright / dark / metal; A noise decay, B tone | SLAP - x2 / x3 / x4 bursts; A spread, B colour | STRING - FM tom / pluck / noise pluck (Karplus-Strong); A FM / damping, B body |
| 4 HISS (noise, hats, metal) | HISS - white / pulse stack / room; A attack, B resonance | METAL - ring / FM bell / cluster; A inharmonicity, B brightness | TAPE - 3 sets; A start point, B crunch |

## The column

On the right, each box beside a lane. **CLOCK**: TEMPO (20-420 BPM) and the display. **BUCKET ECHO** - TIME, REPEATS (it sings at the top), SYNC to the
tempo - fed by each lane's ECHO knob. **WOBBLE** (the LFO) - RATE (0.1-20 Hz, or /8 ... x8 of the beat with SYNC),
SHAPE (sine, ramp, triangle, pulse, double decay, saw, random), DEPTH. Each lane gives the wobble one of its eight
knobs, 10-80 % deep (the WOBBLE function). **SQUASH** (the compressor on the sum) - THRESH, RELEASE, AMOUNT, MAKEUP, the
GR LED. **OUT** - VOLUME, and the WAV / MIDI keys: drag the pattern into your DAW.

## The sequencer

Four lanes of 16 steps. Per step: on / off, **REPEAT** (x2 ... x5), **1 IN N** (1/2 1/3 1/4 1/8 of the passes),
**N IN M** (2/3 3/4 4/5 7/8) or **CHANCE** (10 / 25 / 50 / 90 %), and **parameter locks**. Per lane: **LENGTH**,
**RATE** (/4 /3 /2 3/4 x1 4/3 x2 x3 x4), **DIRECTION** (forward, backward, ping-pong, random), **SWING** (0-15),
**GROOVE** (A, B, C, RND). The master length (SHIFT + LENGTH), 64 patterns (A01 ... D16), a **chain** of up to 16.

- A step key sets or clears its step. **Double-click** a step to lock it: it blinks, and the lane's knobs now write
  into that step (a red ring shows round them). A click on any key ends it.
- A function button in the bottom bar lights while it is active; the step keys then do its job (the strip under the
  lanes shows which step does what for RATE, DIRECTION / GROOVE and WOBBLE).
- **REC**: the tap keys record into the pattern, and knob movements are recorded into the steps as locks.
- **SHIFT** + tap key: mute. SHIFT + a lane's knob: that knob on all four lanes. SHIFT + CLEAR: the whole pattern.
  SHIFT + a pattern slot: added to the chain; SHIFT + PATTERN: the chain cleared. SHIFT + PLAY: follow the DAW or
  run free. SHIFT + RESET: tap tempo.

It runs on the DAW's transport; with the DAW stopped, and in the standalone app, on its own clock (PLAY).

## MIDI and outputs

Notes 36, 37, 38, 39 play voices 1-4 (velocity: their level). **CC 74** moves every TONE knob's filter around the knob - the knobs
stay free. A right click on any knob or switch opens the DAW's menu for it (MIDI learn, automation). Besides the main
output, each voice has its own (four more stereo outputs, off until the DAW turns them on).

## Kits

The bar above the panel: **◀ ▶** step through the kits, a click on the kit's name lists them all, **SAVE** keeps the
four voices as your own kit (`Documents/HD-0815/Kits`, `.hdkit` files), **A- / A+** the window's size (kept, also after
closing). Factory kits: THUNDER, BUNKER, GLASS, RUST, DRONE FIELD. A click on a section's name zooms it in.

## Light and graphics

The bar above the panel: **LIGHT** steps through five scenes (STUDIO, DAYLIGHT, EVENING, STAGE, NIGHT); drag the lamp
in the small field anywhere over the panel - shadows, gloss and reflection follow; **COLOUR** (warm / cool) and
**SHADOW** (soft / hard); a double click goes back to the scene's own. **GFX: HQ / SQ**: HQ renders every knob and key
its own and finest, SQ is lighter for slower computers. All of it is remembered.

## Drag the pattern into your DAW

Under the compressor are two keys, **WAV** and **MIDI**. Grab one and drop it on a track (or the desktop): WAV is the chosen
pattern as you hear it - your sounds, knobs, mutes and the tempo - exactly one pattern long and seamless when it
loops (the tails at its end ring on into its start); MIDI is its notes (the MIDI notes the voices play on, 36..39; velocity from the step). Each drag is a new file in your
Music folder, under HD-0815/Drags.

## Building

```
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
```

JUCE 8 comes from GitHub. The engine's tests and the demo, without JUCE:
`cmake -S tests -B build-tests && cmake --build build-tests && build-tests/engine_tests`.

License: MPL-2.0.
