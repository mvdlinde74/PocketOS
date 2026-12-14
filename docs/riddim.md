# RIDDIM — PocketOS Music Sequencer

Approved project name: RIDDIM (2026-12-14). SID: audio engine; Eline: interaction design; Lotti: visual identity. A playable groovebox, not an audio diagnostic.

## Product scope
8 tracks, 16 steps per pattern, 16 patterns, 60–200 BPM, swing, synthesized percussion/bass/lead, volume/mute/solo, live pattern switching, persistent songs. Views: PATTERN, SYNTH, MIXER, SONG, LIVE. Touch, mouse and keyboard; compact Cardputer layout. Dark PocketOS palette with red percussion, gold bass, green melodies and cyan chiptune accents; preserve the crown and shell identity. Original demo compositions: BABYLON (90 BPM), SILICON REBELLION (128), UNDERGROUND (138), WORLD DOMINATION (150).

## Current main audit
`src/apps/audio/audio.cpp` is an audio diagnostic/control screen; `src/services/audio.cpp` dispatches a single tone command through `platform.audio_tone`; `src/drivers/audio.cpp` exposes readiness and levels. These paths alone do not establish PCM streaming or polyphonic sample-accurate playback. Locate the original party sequencer and inspect the platform audio contract before implementing or extending transport. Preserve existing AUDIO app and behavior.

## Milestones
1. First Beat: recover original sequencer, verify PCM capability and build a 16-step audible Windows loop. If necessary propose a portable PCM contract extension; do not pretend tone commands are polyphonic PCM.
2. Eight-track interactive pattern editor and headless scheduler tests.
3. Synth and mixer, sample-clock timing independent of GUI; no target APIs in application code.
4. Responsive PocketGUI integration, RASTA pixels and KEHMRA only where useful; protect existing shell gestures.
5. Song editor and storage roundtrip.
6. TAB5, Cardputer and WASM qualification with measured resource budgets.
7. Live mode and original demo songs.

## Acceptance gates
Deterministic sample-clock scheduling, simultaneous voices, live edits, bar-boundary pattern switching, identical storage roundtrip, GUI stall isolation, 60-minute underrun-free playback on qualified targets, and target-specific human listening checks. Windows first; no hardware target is declared qualified without evidence. No claim of implementation or green CI from this document.
