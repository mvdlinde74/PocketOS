# PocketOS interactive WebAssembly candidate (G1)

This separate target is the first step from the accepted FOUNTAIN demo to the full 32-app hosted browser OS. It does **not** replace the accepted native baseline or FOUNTAIN.

Run from repository root:

    sh build.sh atum interactive

Then serve the output and the original hello.pos package from localhost (Node 22):

    node src/platform/atum/interactive/serve.cjs src/platform/atum/build/interactive/pocketos.html packages/hello.pos

Alternatively extract the PocketOS-interactive-candidate CI artifact and run `node serve.cjs` from its folder. The read-only loopback server supports the exact hello.pos route. It returns 501 for DOMOTICA endpoints, rejects non-GET requests and unknown paths, and does not expose a generic filesystem or proxy. Enable LOCAL HTTP in the page before fetching the package.

Open http://127.0.0.1:8080/pocketos.html and click IGNITE. Normal touch, mouse or keyboard interaction activates or resumes audio. If interrupted and still blocked, use RETRY AUDIO in diagnostics without rebooting the guest. TEST SOUND plays an independent host oscillator; REPLAY GUEST PCM retries the last actual guest clip. The status shows context, queued frames, guest peak/volume and diagnostic tone count. ENABLE KEYBOARD and document-level key handling support arrows and key fallback; the status exposes received events and original guest axes. Input fields and buttons remain isolated. Owner subsequently confirmed physical keyboard operation; both Web Audio tests were inaudible. TEST MEDIA WAV and PLAY GUEST WAV offer a separate HTML media path; ENABLE MEDIA MODE explicitly requests the playback audio session when supported. These do not imply audible output or prove a root cause. The media path is manually triggered and does not replace the guest's normal streaming audio. The audio status reports context state and queued PCM frames; neither proves audible playback. The script first runs the original FOUNTAIN regression using its pinned upstream sources, then builds a separate PocketOS module and runs its own Node acceptance test before publishing HTML.

Scope: all thirty-two hosted apps (LAUNCHER, CORE, VIDEO, INPUT, AUDIO, RIDDIM, STORAGE, THEME, FOUNTAIN, HELLO, TODO, ANIMATION, FULLSCREEN, CONSOLE, RAM, REGISTRY, LOG, APPMGR, FLAPPY, GROVEGUARD, EVENTTX, EVENTRX, TIME, POCKETCUBE, PERF, LEVEL, GYROACCEL, ORIENTATION, POWER, AIR, DOMOTICA, APPSTORE); mouse/touch via the original shell input ABI, original PCM and test tones via Web Audio, bounded browser-origin localStorage for guest files, fresh-module restart. ATUM validates two independent BOOT images and RAITH's real framebuffer is the only displayed pixel source. Browser input/audio/storage are host adapters; the current RAITH web ABI is display-only. PERF uses a bounded 64 KiB single-threaded guest heap and the host monotonic performance clock; reported rates include browser timer resolution/host effects and are not native-hardware results. The guest console uses the original command parser; the LOG app uses the original logging service. TIME uses browser-local wall-clock time through the original sensor driver and DATETIME service; the IMU adapter uses explicitly enabled live DeviceMotion samples, converts acceleration to g and angular rates to degrees/s, and expires samples after one second. Missing samples show unavailable in all three apps. POWER uses the browser Battery Status API only after explicit request; unsupported browsers show unavailable. Battery voltage and physical power source are unknown, not simulated. AIR exposes only the browser online/offline hint, not actual Internet reachability; WiFi scanning, SSID and RSSI are unavailable. Native AIR scanning is unchanged. DOMOTICA and APPSTORE use a bounded asynchronous GET adapter after ENABLE LOCAL HTTP; only five fixed same-origin /pocketos-api paths, no credentials or redirects, five-second timeout. The included loopback server implements only the hello.pos route; real DOMOTICA endpoints and public deployment are not provided. Native synchronous HTTP remains unchanged. Physical sensor axes and browser permission behavior remain unqualified. An optional IndexedDB boot-image cache is installed explicitly after successful ATUM boot, read back, and compared byte-for-byte with the embedded trusted images before every page boot. Missing, stale or corrupted cache falls back visibly to the embedded bundle. This is a persistent trusted-bundle cache, not an independent bootloader installer or an authenticity signature. Focused canvas keyboard support uses the same WASD/IJKL and action mapping as SDL, routed through the original INPUT driver/service. Focus loss and pause clear held keys; gamepad and physical orientation qualification remain open. LocalStorage is synchronous and origin-bound; it is not crash-durable disk storage or cross-chat persistence. The browser's audio lifecycle and physical touch/storage must be tested separately.

Acceptance gate: Node tests exercise all thirty-two app launches, semantic keyboard axes/action counters and key release, HTTP fixture requests, package storage and RGB565 package rendering, AIR online/offline fixtures, battery valid/zero/unavailable fixtures, IMU fixture roll and unavailable state, bounded allocator reuse/exhaustion and completion of the 31 original PERF cases, PocketCube world save and a fresh-module relaunch, FLAPPY and EVENTTX touch, the original IPC receiver queue payload and a deterministic RTC update and the original CONSOLE version command, original launcher tap, HELLO tap, TODO guest storage across fresh modules, non-silent original PCM delivery to a test sink, RGB565 equality and ATUM rejection of corrupt images. A controlled host double checks explicit audio-context recovery without losing the queued PCM counter. Separate Chromium and WebKit CI tests open the actual generated HTML, check PCM queuing after a click, mouse or emulated tablet touch launcher input, keyboard movement/action counters, release and focus isolation, HTTP opt-in with a real loopback package server, exact package background pixel and reset, pause/resume, reboot and reload persistence, IndexedDB boot-cache installation, exact-match reload and corruption fallback. WebKit runs on the Linux CI host with emulated tablet input; it is not iPad Safari. Browser navigation waits for the real guest's read-only Silk transition state after presentation, not a timed delay: HOME guards taps while the branded reveal is running. The deterministic guest test checks both an ignored mid-reveal tap and a successful post-reveal tap. Physical speaker output, actual mobile gestures and sensor behavior still require device acceptance. Do not mark this target accepted before these tests run.

Remaining: real DOMOTICA endpoint integration and full package screenshot qualification, browser benchmark timing qualification, full RAITH computer contracts for input/audio/storage, hardware capability mapping, independent ATUM package installation without embedded reference, mobile browser qualification and G8. The original Ubuntu tag remains the reference.

## Physical iPad acceptance (manual)

Use a trusted copy of the generated HTML served on an HTTPS origin for motion permission, or use the standalone offline file for boot/display only where Safari supports it. The included loopback server is intentionally not exposed to the LAN. Do not treat an emulated WebKit pass as an iPad pass.

Record device/OS/browser, commit and results:
- IGNITE from a cold page; verify launcher and original graphics.
- Tap CORE and HELLO, then return Home; test rapid taps and rotate/return to the page.
- Manual IGNITE may play the original startup sound; normal interaction retries audio after background/foreground. PCM counters alone are not speaker evidence.
- Save a TODO item; reboot and reload on the same origin; verify the item.
- Enable motion if offered; tilt and check axes and unavailable handling after disabling.
- POWER may legitimately report unavailable; AIR cannot scan WiFi in Safari.
- Open Store and Chronicles offline; check Create is disabled, chapter paging
  and return to catalogue. Accepted web-format entries expose launch
  availability rather than running unsupported native code. Explicit legacy
  package diagnostics require the configured same-origin package server;
  DOMOTICA is deliberately not configured.
- Record native ChatGPT cold boot separately from standalone Safari.

Protect the pixels.

## Public auto-boot

The [public browser runner](https://vincentteuben.github.io/PocketOS/) is staged from this exact compiled HTML with public boot mode enabled. It starts without sound or sensor activation; the portable developer candidate still uses IGNITE. See [public boot acceptance](../../../../doc/PUBLIC_BOOT.md) for deployment, manual fallback and qualification.


## RIDDIM V2 on the interactive WASM target

Audio activates on the first normal browser gesture. Launch RIDDIM to open
the V2 pad sequencer directly. Same native guest workspace, Dushi synth, Player,
bank, mixer, sampler and project codec; the browser is an optional PCM
provider, never a second song engine or UI renderer. The original FOUNTAIN
build remains separate. See [CONTROLS](../../../../CONTROLS.md).

Playback requests 1024 interleaved stereo frames at 44.1 kHz from four
bounded 256-frame guest callbacks; the browser schedules copied AudioBuffers
on the AudioContext clock with at most six queued nodes and 120 ms horizon.
A full queue does not advance the guest callback; a failed write retains
one bounded block. Browser/tab stalls may cause audible gaps; playback
resumes from the guest cursor, not a wall-clock catch-up. Legacy clips and
one-second draft auditions use a looping AudioBuffer with queued replacement
at a cycle boundary. Pause, page hide, reboot and stop release scheduled
nodes; transport is stopped rather than claiming sample-exact resume.

Sampler Record requests getUserMedia only on explicit guest action, and only
with sound enabled and an available secure-origin capture API. The diagnostic
microphone status reports permission pending, capture, or error. Stop/leave,
pause, page hide and reboot detach and release every track; a late permission
grant is also stopped. Capture uses the browser's main-thread
ScriptProcessor compatibility path, silent output (no monitoring), a bounded
FIFO and rational averaging to 16 kHz PCM16 mono. This is not a low-latency
AudioWorklet qualification. The existing limit is 32,768 samples. A denied
or unavailable input yields no committed take; stop and retry after
permission is available. The project limit is 110,000 bytes and sample WAV
limit is 66,048, only for the two exact RIDDIM paths; general files remain
64 KiB, total localStorage remains 256 KiB. No automatic microphone access.

Test evidence: the deterministic host queue and permission-race tests run
in the interactive build; the compiled guest acceptance exercises RIDDIM
stream, loop audition, fixture capture, larger project save/reload and
detach. Real-browser tests exercise scheduled non-silent PCM and Stop.
Physical sound quality, microphone permission/recording, iPad Safari and
latency/underrun behavior remain manual acceptance tasks.

## Native high-density browser candidate

The regular runner remains 800×480 RGB565. The same interactive builder also
compiles a separate 1600×960 PocketOS guest and the exact pinned RAITH web
kernel with only target dimensions changed. `hidpi/pocketos.html` is standalone;
Pages staging publishes it as `hidpi.html` with independent `hidpi.json` provenance.
No browser-side bitmap enlargement is used to manufacture the extra pixels.
The host rejects guest/RAITH dimension mismatches, uses actual canvas dimensions
for touch mapping and separates boot cache entries. App data remains shared on
the same origin. Browser RAM and scanout traffic increase: the guest RGB565
framebuffer is 3,072,000 bytes instead of 768,000; all full-resolution copies
are four times larger. The standard runner and embedded framebuffer budgets
are unchanged. Node tests use the real compiled pair, verify exact full-frame
transport, launcher touch, TODO hardware input and TIME/RIDDIM; device FPS,
visual acceptance and app-by-app HiDPI layout qualification remain separate.

The interactive and HiDPI browser guests use the 160×36 palette/RLE boot wordmark (same nine animated slices and relative layout, reduced source resolution). Native targets retain the full-resolution resource. The build reports and checks both BOOT image sizes against the unchanged pinned ATUM layout: RAITH ≤ 4096 bytes, PocketOS ≤ 1,044,480 bytes, including headers. Regenerate the compact asset with `python3 tools/generate_compact_boot_logo.py`.
