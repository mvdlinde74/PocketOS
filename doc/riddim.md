# RIDDIM — PocketOS Music Sequencer

Approved project name: RIDDIM (2026-12-14). SID: audio engine; Eline: interaction design; Lotti: design guardrails and review; Uncle Bob: TDD and architecture. A playable groovebox, not an audio diagnostic.

## V2 facelift — approved direction (2026-12-18)

See [RIDDIM V2 contracts and architecture](riddim-v2-architecture.md) for
the approved eight-screen design (seven functional; Project & Share visual
only) and step-1 contract proposal. The existing app, formats and historical
qualification below remain V1 until separately migrated and tested.

## V1 product scope
8 tracks, 16 steps per pattern, 16 patterns, 60–200 BPM, swing, synthesized percussion/bass/lead, volume/mute/solo, live pattern switching, persistent songs. Views: PATTERN, SYNTH, MIXER, SONG, LIVE. Touch, mouse and keyboard; compact Cardputer layout. Dark PocketOS palette with red percussion, gold bass, green melodies and cyan chiptune accents; preserve the crown and shell identity. Original demo compositions: BABYLON (90 BPM), SILICON REBELLION (128), UNDERGROUND (138), WORLD DOMINATION (150).

## Current main audit
`src/apps/audio/audio.cpp` is an audio diagnostic/control screen; `src/services/audio.cpp` dispatches a single tone command through `platform.audio_tone`; `src/drivers/audio.cpp` exposes readiness and levels. These paths alone do not establish PCM streaming or polyphonic sample-accurate playback. Vincent confirmed that the original sequencer no longer exists; build RIDDIM anew. Investigate existing instrument playback. `src/pocketos/platform.h` already exposes nonblocking `audio_play_pcm_s16`; `tests/hosted_pcm.cpp` covers SDL PCM conversion and playback, but continuous streaming is not yet qualified. Preserve existing AUDIO app and behavior.

## Milestones
1. First Beat: investigate existing instrument playback, verify continuous PCM capability and build a 16-step audible Windows loop. If necessary propose a portable PCM contract extension; do not pretend tone commands are polyphonic PCM.
2. Eight-track interactive pattern editor and headless scheduler tests.
3. Synth and mixer, sample-clock timing independent of GUI; no target APIs in application code.
4. Responsive PocketGUI integration, RASTA pixels and KEHMRA only where useful; protect existing shell gestures.
5. Song editor and storage roundtrip.
6. TAB5, Cardputer and WASM qualification with measured resource budgets.
7. Live mode and original demo songs.

## Acceptance gates
Deterministic sample-clock scheduling, simultaneous voices, live edits, bar-boundary pattern switching, identical storage roundtrip, GUI stall isolation, 60-minute underrun-free playback on qualified targets, and target-specific human listening checks. Windows first; no hardware target is declared qualified without evidence. No claim of implementation or green CI from this document.

## First Beat preview implementation
Windows opt-in: RIDDIM launcher app, editable 8x16 grid, tempo adjustment and one-bar PCM audition. Two static mono buffers preserve the borrowed PCM lifetime on the current hosted adapter (replacement occurs on the Core thread). The existing platform hook is one-shot playback, not live streaming; edits apply on the next preview. Synth is deterministic fixed-point PCM with eight synthesized voices and level/mute/solo model. No claim of live looping, stop, independent audio thread, song persistence, other targets or human listening acceptance. Headless CI covers scheduler and synth. Windows build/listening still requires qualification.

## Mixer preview
PATTERN/MIXER view toggle; per-track 0–100% gain, mute and solo controls. Edits take effect on the next one-bar audition (not during the already queued clip). Hosted smoke exercises the actual mixer event callbacks and verifies all-muted PCM is silent. The existing clip transport remains unchanged.

## Repeating clip transport
Windows LOOP/STOP repeats the current rendered bar at the hosted source cursor, with no GUI-triggered retrigger. PREVIEW switches back to one-shot playback. Leaving RIDDIM stops the loop source; already queued device frames may drain. Edits take effect on the next start or preview. The hosted pump still runs on the Core thread: no independent audio callback, no guarantee against GUI stalls or underruns, no live boundary-synchronized edits. Optional appended platform hook leaves unsupported targets unchanged. Smoke tests cover source wrap, stop and exit.

## Pattern bank and storage
16 independently editable patterns, P01 initially populated and P02–P16 empty. Use previous/next, SAVE and LOAD. Explicit saves use a versioned 458-byte little-endian format with checksum and bounds validation; failed loads preserve current edits. Loading is explicit (no autosave, no automatic overwrite). Windows smoke checks the actual app storage path and rendered PCM roundtrip; headless tests check the codec. Switching a pattern does not change an already running loop until restarted. Song arrangement and live boundary switching remain open.

## Live queued edits
During LOOP, pattern selection, pads, gain/mute/solo, tempo and successful bank loads render a replacement bar into scratch storage. The optional hosted queue hook copies it into one of two bounded adapter-owned buffers; the latest successful request replaces earlier pending edits. The audio source switches only at a bar boundary, retaining the fractional source cursor for the same sample rate and channel count. STOP and one-shot playback cancel pending edits. This is source-boundary switching, not proof of glitch-free device playback: the Core-thread pump still needs underrun and GUI-stall qualification. Each edit renders a bar synchronously; CPU cost and drag behavior need profiling. Hosted smoke verifies pending pointer stability, boundary activation and cancellation.

## Instrument editor
SYNTH view adds per-track pitch (50–200%), decay (25–200%) and waveform (AUTO/triangle/square/saw/noise). Taps cycle values in bounded increments; AUTO preserves the original instrument sound. Edits use the existing next-bar queue. Bank format v2 is 842 bytes, reads v1 (458 bytes) with default instrument settings, and writes v2 only. Headless regression covers changed PCM and legacy migration; Windows smoke checks a synth control changes preview samples. No claim of full ADSR, filter, keyboard note entry or physical listening acceptance.

## Song arranger
SONG view: arrange 1–16 bars referencing P01–P16, tap a slot to cycle its pattern. PLAY SONG renders a bounded mono snapshot and loops the complete arrangement; STOP releases its source. Pattern and arrangement edits during song playback affect the next start, not the snapshot. Explicit separate SAVE SONG / LOAD SONG use a checked 26-byte record; save the bank separately. Maximum song PCM storage is 2,048,000 bytes on the Windows-only app. Rendering is synchronous, each bar has its own tempo and rounded length. No independent realtime callback, seamless cross-bar envelope, live song replacement or physical audio acceptance claimed.

## Island presets (DUSHI-001, Team Dushi, 2026-12-18)
ISLANDS (bottom right of the pattern grid, all widths) opens an app-local picker with six original Aruba/Jamaica patterns by Team Dushi: TWO ISLANDS (96 BPM, tumba bass + tambú), IRIE DROP (76, one drop), YARD SHAKE (100, dancehall), DEMBOW DUSHI (92), TAMBU NIGHT (88, tambú + wiri) and COMBINA 297 (124). Tapping one copies it into the **first empty slot** (no pad and no melody note) and selects that slot; a slot with any note is never written. With no empty slot the bank stays byte-identical and the status reads BANK FULL / NOTHING CHANGED. The preset becomes an ordinary editable pattern using the existing tracks, synth and melody fields; nothing is saved until the user taps SAVE, so bank/song formats, storage paths and global UI are unchanged. Any header control or PATTERN closes the picker. A running loop picks up the loaded slot at the next bar, as with other edits.

Evidence: `tests/riddim_presets.cpp` (via `sh tests/riddim.sh`) checks every preset fits the v3 bank bounds, renders deterministic, non-silent and mutually different PCM, loads into P02 on a factory bank without touching P01, skips slots with only a melody note or one pad, leaves a full bank and its selection unchanged, rejects invalid indices and survives the SAVE/LOAD codec. RAITH NULL smoke (with RIDDIM enabled) opens the picker, loads TWO ISLANDS, compares preview PCM to the headless render and restores the stored bank. Captured at 800×480 only; Android portrait (720 px logical width) layout follows the same proportional geometry but has no capture yet. No physical listening or device acceptance claimed; the patterns are musical sketches for ears to judge.

## Local acceptance and bounds recovery
Run `sh tests/riddim.sh` with g++ (or CXX) and UBSan, no platform SDK. On 2026-12-14 all four original headless tests from a6765ab passed locally using files verified against GitHub blob hashes; the updated synth header and new limits test also passed locally, together with the original four tests. Limits coverage includes all byte-valued pitch/decay inputs, 16 bars at 60 BPM (1,024,000 samples), an undersized buffer, an untouched end guard and invalid tempo. UI pitch/decay stepping now clamps to 200 before wrapping to its minimum. GitHub Actions for a6765ab reported nine failures in 3–4 seconds with absent steps/logs; infrastructure failure is suspected but not proven. No hosted GUI or device acceptance inferred from the headless results.

## Windows first physical feedback (2026-12-14)
Vincent reported audible RIDDIM output on a physical Windows PC and supplied a photo showing the launched pattern editor. The original standard PocketGUI buttons clipped their normal-size labels (PRE…, LO…, SYN…, SON…, MIX…). First app-local UX repair: compact Small text, dark workstation surface beneath the Silk title bar, stronger track contrast, clearer four-step group separation and selected button states. No global theme or audio changes; existing touch coordinates are preserved. Windows acceptance now captures pattern and mixer PPM screenshots for the build artifact. The new appearance still requires visual confirmation on the physical PC; no screenshot or test pass claimed from code alone.

## Fullscreen workstation
RIDDIM now opts into PocketOS' existing fullscreen app flag. Silk titlebar is hidden only in RIDDIM, with a compact local RIDDIM heading and HOME button. Controls and touch hit areas move up 48 pixels, expanding the eight-track grid by six pixels per row at 800×480; SONG also gains vertical space. HOME uses normal launcher navigation and the app exit hook stops loop playback. Existing configurable Silk swipe gestures remain untouched. This does not maximize the host RAITH window or change the global theme. Hosted smoke checks the fullscreen flag, upper-left background, shifted input and HOME/loop cleanup; CI and visual acceptance remain separate.

## Dushi synth integration candidate

Team Dushi (Michel / mvdlinde74), MIT, [PR #23](https://github.com/vincentteuben/PocketOS/pull/23),
donor head `2751b42837f8a23e652af2b822481953a48949a6`: PolyBLEP saw/square,
sine/triangle/noise, trapezoidal resonant SVF low-pass, ADSR and soft saturation.
The V2 port is [SynthRuntime](../src/apps/riddim/v2/synth_runtime.h), implementing
`InstrumentRuntime` with exact VoiceId releases, 1–8 preallocated independent
voices, deterministic oldest-voice stealing, 8–192 kHz, stereo Q1.30 and
explicit prepare/panic. Tonal notes at or above Nyquist return Unsupported;
cutoff is limited to 45% of sample rate internally without changing the patch.
The runtime accepts the full contract ADSR range, including zero duration.
Event dispatch occurs at the current render boundary, not a local event queue.

The adapted donor editor uses a `SynthPatch` draft and a shared
`PocketGUIKnob` (see [gui.h](../src/pocketos/gui.h)) and PocketGUI buttons.
Its six controls show Hz, normalized resonance/sustain and ms (editor
0–5000 ms, quadratic travel; runtime supports the full contract).
In the legacy app, AUDITION uses the existing double-buffered 16 kHz mono
clip submission and bounded stereo-to-mono conversion of the V2 runtime.
This is explicitly not the continuous V2 Player, tracker channel assignment,
patch persistence, General MIDI, sampler or complete facelift. The existing
V1 pattern engine remains untouched. Target builds, touch capture, visual
and physical listening acceptance must precede cutover.

## V2 native workspace — first integrated candidate (2026-12-19)

Open RIDDIM and tap **RIDDIM V2** on a framebuffer at least 800×480. V1
remains the default and is not migrated. See [controls](../CONTROLS.md#riddim-v2-workspace-opt-in-candidate).
The candidate includes SongStore, DataGrid tracker, Dushi synth editor with
Knob and computed filter/ADSR graphs, internal preset bank, WaveformView
sampler with built-in generated kick and PCM16 WAV import, PianoKeyboard
step entry, channel mixer and measured LevelMeter, and pattern arrangement.
The project panel is informational only. Instruments are assigned by ID to
channels and all editors work against the same in-memory SongStore.

The temporary playback adapter renders bounded 16 kHz interleaved stereo
clips (at most 64000 frames) synchronously and submits them to the existing
loop API. It repeats a fixed clip, not a live sequencer; the audition is a
one-second repeating clip. Stop before edits; there is no live note audio,
recording, genuine GM provider, hardware bank, full-length song playback,
project persistence, export, or live metering. A V2 cutoff above the
preview Nyquist limit is constrained by SynthRuntime. A WAV import is kept
in memory for the session, not copied to persistent storage. The UI is an
initial implementation of the approved design, not visual acceptance.
Small framebuffers keep V1; the V2 workspace is allocated lazily (PSRAM on
Tab5) and retains its buffer for the borrowed audio API. The target memory,
latency, display and audio quality still need real device acceptance.

Run `sh tests/riddim.sh` (contract, store, WAV, sample, bank, clip and legacy
regressions) and `sh tests/pocketgui.sh normal` / `sanitize` (actual native
widgets, bounded drawing recorder and control-to-Song-to-PCM integration).
No simulated hardware pass is claimed.


## V2 continuous Player and project storage — next candidate (2026-12-19)

The following supersedes the clip-only workspace description **on supported
RAITH adapters**. ContinuousPlayer implements the Player contract using
two bounded owned snapshots, lock-free 32-bit queue/ownership words, stable
voice mapping, exact rational event frames, block mixing, coherent atomic
status/level snapshots and a non-droppable panic flag. Pattern playback
loops indefinitely; Song follows the arrangement once, releases at its end
and drains tails up to the configured cap. No whole-song PCM allocation.

The append-only built-in app/platform PCM pull extension supplies 44.1 kHz
stereo, at most 256 frames per invocation, through the existing RAITH
audio pump (NULL and hosted Linux/Windows); partially accepted writes retain
a bounded block until written. Detaching fences callback lifetime. This
is a continuous engine, not a claim that the GUI-driven RAITH pump meets
real-time latency/underrun targets. Other targets keep the earlier bounded
clip path. Draft instrument audition remains a one-second looping clip.

The tracker exposes playhead, live keyboard audition/velocity/length/
explicit release, armed quantized note recording, live mixer/master
controls and rendered block peaks. Project Save/Open uses the independent
RV2P version 1 file in `apps/riddim-v2.project`, explicit little-endian
fields, original IDs and next-ID counters, CRC32 and embedded imported
PCM16 (built-in kick regenerated). Decode validates structure, references
and asset identity in separate scratch storage before changing the live
song. Save uses the existing file API; crash-safe atomic replacement is
not established. No external GM bank, MIDI device provider, microphone
PCM input or export/share is implemented. No physical listening,
device memory or latency qualification has been performed locally.

The headless Player test covers long arrangement, waveform-independent
block sizes, overlap, live note capture, mix, panic, snapshot handoff and
concurrent status/control. The workspace integration test drives the
actual widgets and mocked pull source; RAITH native acceptance additionally
exercises stream start, consumption and detach when CI runs.

## Additional PCM providers and expanded bank

Android native uses a bounded stereo 44.1 kHz AudioTrack streaming queue,
preserving partial writes in the native pump. Explicit microphone requests
use AudioRecord at 16 kHz mono; permission is requested but recording
requires a new tap. Windows/Linux hosted RAITH capture opens an independent
SDL3 recording stream at 16 kHz mono, only on the explicit request. Legacy
SDL2 uses the existing mono capture device/rate and a 44.1 kHz stereo
output queue (including clip and loop adaptation). These are GUI/update-
pumped adapters, not hard real-time threads; underruns, physical input and
latency on target still need acceptance. RAITH NULL has no fake microphone
provider. Browser interactive, Tab5 and Cardputer do not currently enable
the RIDDIM app in their target profiles and are not claimed as supported.

Bank key `RIDDIM.GM_MAP.V1` resolves 128 original procedural patches in
16 GM-numbered categories. `RIDDIM.INTERNAL.V1` retains its existing eight
programs and project compatibility. This is a software approximation
bank, not a soundfont, MIDI transport, a hardware instrument bank, or a
claim of acoustic fidelity. Unknown bank keys fail explicitly.

Sampler capture is bounded to 32,768 mono samples (2.048 s at 16 kHz);
the asset is trimmed, pitched, auditioned and saved through the existing
PCM/project path. The current one-user-asset profile avoids overwriting
an imported or recorded sample still referenced by a channel. It does not
yet support multiple takes, longer live recording, or file export.

## Interactive WASM milestone

The 800×480 interactive guest profile now includes RIDDIM (V1 and V2); the
browser host supplies bounded Web Audio output and optional explicit
microphone input. This is the same player, bank and sampler code, not a
JavaScript remake. One raw capture is limited to 32,768 mono samples,
recorded at 16 kHz. A bounded browser project may save/reload on the
same origin. The previous native-only provider limitations are superseded
for this candidate; actual mobile/Safari speaker and microphone
qualification, jitter and underruns remain manual tests.


## WASM touch and synth audition follow-up

RIDDIM owns both vertical swipes (legacy and V2) so a drag cannot trigger
HOME/PULSE. Explicit HOME/Escape and other apps' default SILK controls remain.
The V2 synth oscillator and knobs can edit the draft during audition:
replacement PCM is rendered into the unused half of the existing preview
buffer, queued by copy for the next one-second cycle when supported, or
safely replaced immediately with the alternate immutable slot. This is
loop-boundary preview, not sample-accurate live DSP parameter automation.
Apply and Tracker detach audition before the buffer can be reused.
