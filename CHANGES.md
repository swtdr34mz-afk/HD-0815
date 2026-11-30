# HD-0815 – changes

The newest first. To release a new version: raise the number in VERSION and put its notes here under
"## <the new number>". After the merge into main the release is made by itself (auto-release.yml), the
downloads are built into it, and the website and the Discord post follow.

## 0.1.0
The first version. A 4-voice drum and drone synthesizer in the spirit of the Erica Synths Pērkons HD-01:
- Four voices, three engines each with three modes (36 sounds): fold drum, wavetable drum, resonant BD, complex FM drum, resonant snare, slap, Karplus-Strong string tom, noise hat, metal, sample hats
- Per voice ALGO / MODE / VCF (LP / BP / HP) and TUNE, DECAY, PARAM 1, PARAM 2, CUTOFF, DRIVE, FX SEND, LEVEL; DECAY fully right drones
- BBD delay (time, feedback, sync), LFO (7 waves, free or synced, one destination per voice), bus compressor with GR LED
- The sequencer: 4 x 16 steps, ratchets, odds and probability, parameter locks and knob recording, per row last step, speed, play mode, shuffle and groove; 64 patterns and chains
- 5 factory kits and your own; MIDI notes 36-39, CC 74 on the cutoffs, MIDI learn by right click; four extra outputs, one per voice
- The panel with the colours turned round: light grey with black print, dark metal cheeks, toggle switches, mechanical keys
- VST3 for Windows, VST3/AU/Standalone for the Mac (installer .pkg), VST3/LV2/Standalone for Linux
