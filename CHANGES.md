# HD-0815 – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.0
- **STEMS**: one click and every drum is a WAV of its own, plus the whole mix, all the same length from the first beat on. They land in Documents/swtdr34mz/HD-0815/Stems <!-- no-announce -->

## 1.9
- Fix: closing the window while the kit menu or the SAVE dialog is open no longer crashes the DAW

## 1.8
- In D4WN: patterns BEAT can't show (a speed or direction of their own) are safe now. BEAT could take one for an empty pattern and write over it <!-- no-announce -->

## 1.7
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner one picture is stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.6
- UNDO and REDO in the top bar, for steps, chain and kit (Ctrl/Cmd + Z, with Shift to go forward). <!-- no-announce -->
- In D4WN, BEAT shows the pattern and plays your chain as the song: the machine adds its ratchets, odds, locks, shuffle and groove. <!-- no-announce -->
- Fix: a step or a note that came just while you edited the pattern is played, not lost. <!-- no-announce -->

## 1.5
- The toggle switches are rebuilt as real 3D models: up, down and middle now read at a glance. <!-- no-announce -->

## 1.4
- Fix: TEMPO works while your DAW is stopped; while it plays, the DAW's tempo counts. <!-- no-announce -->
- Uses almost no CPU while nothing plays. <!-- no-announce -->

## 1.3
- Sound: cleaner metal - HISS / PULSE STACK, METAL / RING and SNAP / METAL no longer carry folded overtones beside their pitch. <!-- no-announce -->
- Fix: HISS / ROOM at 96 kHz and above read outside its memory (noise, possibly a crash). <!-- no-announce -->

## 1.2
- Smoother knobs and keys while the sequencer runs: the keys no longer redraw themselves on every step, so turning a knob does not stutter or jump
- A knob dragged right after a double click (reset) goes on from the default instead of jumping back

## 1.1
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->

## 0.6
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.5.11
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.5.10
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.5.9
- Mac: the download is back (the previous version was released without it). <!-- no-announce -->

## 0.5.8
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.5.7
- SWTD Link: in the D4WN DAW the step rack names its lanes after the four voices, locks their own knobs per lane and switches the machine to DAW mode <!-- no-announce -->

## 0.5.6
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.5.5
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.5.4
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.5.3
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.5.2
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.5.1
- Tooltips explain every knob, switch and key: hover one for a line on what it does (from the new manual on the homepage). The ? in the top bar opens the manual and turns the tooltips on or off.

## 0.5.0
 New: SETUP in the top bar - MODE DAWLESS (the sequencer plays) or DAW (the sequencer stays quiet, your DAW plays the voices by MIDI notes), OUTS MIX or SPLIT (a voice with its own output plays only there; MIX keeps the own outputs silent so Logic no longer doubles them), and the MIDI notes in the General MIDI map (36, 38, 42, 46; older projects keep 36-39). (Thanks Mywpmusic and Manu Mistral for the ideas!)

## 0.4.1
- Fix: no more click when SQUASH MAKEUP, DIRT or a voice LEVEL jumps - they glide now.

## 0.4.0
- A long, low desk instead of a square one: CLOCK, BUCKET ECHO, WOBBLE, SQUASH and OUT moved into a column on the right, each box as tall as the lane beside it
- One family of keys: the function and transport keys are now the same kind of key as the steps, bigger and easier to hit
- Under each lane's steps a fine black line per beat with the beat's number
- The strip with the steps' meanings is gone: with RATE, DIRECTION, GROOVE or WOBBLE held, the display shows what the step under the mouse would choose
- The lanes' switches sit centred under the engine window, the name centred in its segment

## 0.3.0
- A panel of its own: four lanes, one per voice - its name, engine window, switches and eight knobs right beside its sixteen steps
- Step keys in the style of a classic poly's program keys: matte dark caps with a round LED in each, grey tap keys with an amber LED
- The deck along the top: CLOCK, BUCKET ECHO, WOBBLE, SQUASH and OUT with the WAV / MIDI drag keys
- The functions in one bar at the bottom, the steps' meanings in a strip right above it
- Own names: lanes THUNDER, RUMBLE, CRACK, HISS; ENGINE, FLAVOR (A-C), FILTER; PITCH, DECAY, SHAPE A/B, TONE, DIRT, ECHO, LEVEL; LENGTH, RATE, SWING, DIRECTION, REPEAT, 1 IN N, N IN M, CHANCE; the engines FOLDER, WAVES, BOOM, FM, SNAP, SLAP, STRING, HISS, METAL, TAPE
- Your projects, kits and patterns load as before (the parameters keep their IDs)

## 0.2.1
- Larger print on the panel, the small print most of all: easier to read, also on a 1080p screen.

## 0.2.0
New: drag the pattern into your DAW. Under the compressor are two keys, WAV and MIDI: grab one and drop it on a track. WAV is the pattern as you hear it (your sounds, knobs, mutes and tempo), exactly one pattern long and seamless when looped; MIDI is its notes (the MIDI notes the voices play on, 36..39; velocity from the step)
The dragged files are kept in your Music folder under HD-0815/Drags

## 0.1.0
The first version. A 4-voice drum and drone synthesizer in the spirit of the Erica Synths Pērkons HD-01:
- Four voices, three engines each with three modes (36 sounds): fold drum, wavetable drum, resonant BD, complex FM drum, resonant snare, slap, Karplus-Strong string tom, noise hat, metal, sample hats
- Per voice ALGO / MODE / VCF (LP / BP / HP) and TUNE, DECAY, PARAM 1, PARAM 2, CUTOFF, DRIVE, FX SEND, LEVEL; DECAY fully right drones
- BBD delay (time, feedback, sync), LFO (7 waves, free or synced, one destination per voice), bus compressor with GR LED
- The sequencer: 4 x 16 steps, ratchets, odds and probability, parameter locks and knob recording, per row last step, speed, play mode, shuffle and groove; 64 patterns and chains
- 5 factory kits and your own; MIDI notes 36-39, CC 74 on the cutoffs, MIDI learn by right click; four extra outputs, one per voice
- The panel with the colours turned round: light grey powder-coated steel with black print, dark anodized cheeks with their screws
- Rendered like the real thing: every knob and key its own plastic and its own use (polish, grime, a thumb's shine, now and then a print), their shadows traced in the lamp's light; chrome bat toggles traced in light; the coat's fine orange-peel, its patches, the lamp's broken reflection, a few years of wear
- LIGHT: five scenes (STUDIO, DAYLIGHT, EVENING, STAGE, NIGHT), the lamp dragged anywhere, COLOUR warm / cool, SHADOW soft / hard; in a dim room the LEDs glow; remembered
- GRAPHICS HQ / SQ: HQ renders every part its own and finest, SQ is lighter for slower computers (remembered)
- VST3 for Windows, VST3/AU/Standalone for the Mac (installer .pkg), VST3/LV2/Standalone for Linux
