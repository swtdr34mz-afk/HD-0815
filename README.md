# HD-0815

A 4-voice drum and drone synthesizer in the spirit of the Erica Synths **Pērkons HD-01**, with its colours turned
round, as a **VST3** for Windows, the Mac and Linux, an **AU** for the Mac, an **LV2** for Linux and a **standalone
app**. By **swtdr34mz**.

Unofficial: not made, endorsed or supported by Erica Synths. Its own engines, wavetables, hat samples, kits and
patterns.

![HD-0815](docs/panel.png)

## Download

[Releases](https://github.com/swtdr34mz-afk/HD-0815/releases/latest): `HD-0815-<version>-Windows.zip` (the VST3),
`HD-0815-<version>-macOS.pkg` (the installer: VST3, AU and app), `HD-0815-<version>-Linux.tar.gz` (VST3, LV2, app).

**Windows:** the folder `HD-0815.vst3` into `C:\Program Files\Common Files\VST3\`.
**Mac:** double-click the `.pkg` (the first time: System Settings -> Privacy & Security -> Open Anyway).
**Linux:** the `.vst3` into `~/.vst3/`, the `.lv2` into `~/.lv2/`.

Join the Discord for bugs and wishes. Support: [ko-fi.com/swtdr34mz](https://ko-fi.com/swtdr34mz)

## The voices

Four voices, the same layout each: **ALGO** (1-3), **MODE** (1-3) and **VCF** (LP / BP / HP) switches, and eight knobs -
**TUNE, DECAY, PARAM 1, PARAM 2, CUTOFF, DRIVE, FX SEND, LEVEL**. A digital engine, then a multimode filter with a
little saturation, then the overdrive (DRIVE is its dry/wet: fully left bypassed, fully right everything through it at
its hardest). **DECAY fully right: the voice drones** - it sounds without being triggered. The window over each voice
shows its engine and what PARAM 1 / PARAM 2 do there.

| Voice | ALGO 1 | ALGO 2 | ALGO 3 |
|---|---|---|---|
| 1 (kicks) | FOLD DRUM - clean / noise / pulse transient; P1 pitch env, P2 fold | WAVETABLE DRUM - 3 tables; P1 pitch env, P2 surf | RESONANT BD - pure / FM / growl; P1 pitch env, P2 tone |
| 2 (drums, toms, synth) | FOLD DRUM | WAVETABLE DRUM | COMPLEX DRUM - FM, sine / tri / square; P1 pitch env, P2 mod freq |
| 3 (snares, claps, toms) | RESONANT SNARE - bright / dark / metal; P1 noise decay, P2 tone | SLAP - x2 / x3 / x4 bursts; P1 spread, P2 colour | STRING TOM - FM tom / pluck / noise pluck (Karplus-Strong); P1 FM / damping, P2 body |
| 4 (noise, hats, metal) | NOISE HAT - white / pulse stack / room; P1 attack, P2 resonance | METAL - ring / FM bell / cluster; P1 inharmonicity, P2 brightness | SAMPLE HATS - 3 sets; P1 start point, P2 crunch |

## The master

**TEMPO** (20-420 BPM), the display, **VOLUME**. The **BBD delay** - TIME, FEEDBACK (it sings at the top), SYNC to the
tempo - fed by each voice's FX SEND. The **LFO** - RATE (0.1-20 Hz, or /8 ... x8 of the beat with LFO SYNC), WAVE (sine,
ramp, triangle, pulse, double decay, saw, random), MOD LVL. Each voice gives the LFO one of its eight knobs, 10-80 %
deep (MOD). The **compressor** on the sum - THRESHOLD, RELEASE, COMP (how hard), GAIN, the GR LED.

## The sequencer

Four rows of 16 steps, one per voice, a TAP key at each row's end. Per step: on / off, **ratchets** (x2 ... x5),
**odds** (ODDS 1: 1/2 1/3 1/4 1/8, ODDS 2: 2/3 3/4 4/5 7/8 of the passes) or **probability** (10 / 25 / 50 / 90 %), and
**parameter locks**. Per row: **LAST** step, **SPEED** (/4 /3 /2 3/4 x1 4/3 x2 x3 x4), **PLAY MODE** (forward, backward,
ping-pong, random), **SHUFFLE** (0-15), **GROOVE** (A, B, C, RND). The master length (SHIFT + LAST), 64 patterns
(A01 ... D16), a **chain** of up to 16 patterns.

- A step key sets or clears its step. **Double-click** a step to lock it: it blinks, and the voice's knobs now write
  into that step (a red ring shows round them). A click on any key ends it.
- A function button lights while it is active; the step keys then do its job (the legends under the rows show which
  step does what for SPEED, PLAY MODE / GROOVE and MOD).
- **REC**: the tap keys record into the pattern, and knob movements are recorded into the steps as locks.
- **SHIFT** + tap key: mute. SHIFT + a voice knob: that knob on all four voices. SHIFT + CLEAR: the whole pattern.
  SHIFT + a pattern slot: added to the chain; SHIFT + PATTERN: the chain cleared. SHIFT + PLAY: follow the DAW or
  run free. SHIFT + RESET: tap tempo.

It runs on the DAW's transport; with the DAW stopped, and in the standalone app, on its own clock (PLAY).

## MIDI and outputs

Notes 36, 37, 38, 39 play voices 1-4 (velocity: their level). **CC 74** moves every CUTOFF around its knob - the knobs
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
