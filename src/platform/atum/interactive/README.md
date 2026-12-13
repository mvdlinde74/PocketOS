# PocketOS interactive WebAssembly candidate (G1)

This separate target is the first step from the accepted FOUNTAIN demo to the full 31-app hosted browser OS. It does **not** replace the accepted native baseline or FOUNTAIN.

Run from repository root:

    sh build.sh atum interactive

Then serve the output from localhost:

    python3 -m http.server 8080 --bind 127.0.0.1 --directory src/platform/atum/build/interactive

Open http://127.0.0.1:8080/pocketos.html and click IGNITE. If audio is interrupted, click ENABLE SOUND to resume the existing audio context without rebooting the guest. The audio status reports context state and queued PCM frames; neither proves audible playback. The script first runs the original FOUNTAIN regression using its pinned upstream sources, then builds a separate PocketOS module and runs its own Node acceptance test before publishing HTML.

Scope: twenty-nine original apps (LAUNCHER, CORE, VIDEO, INPUT, AUDIO, STORAGE, THEME, FOUNTAIN, HELLO, TODO, ANIMATION, FULLSCREEN, CONSOLE, RAM, REGISTRY, LOG, APPMGR, FLAPPY, GROVEGUARD, EVENTTX, EVENTRX, TIME, POCKETCUBE, PERF, LEVEL, GYROACCEL, ORIENTATION, POWER, AIR); mouse/touch via the original shell input ABI, original PCM and test tones via Web Audio, bounded browser-origin localStorage for guest files, fresh-module restart. ATUM validates two independent BOOT images and RAITH's real framebuffer is the only displayed pixel source. Browser input/audio/storage are host adapters; the current RAITH web ABI is display-only. PERF uses a bounded 64 KiB single-threaded guest heap and the host monotonic performance clock; reported rates include browser timer resolution/host effects and are not native-hardware results. The guest console uses the original command parser; the LOG app uses the original logging service. TIME uses browser-local wall-clock time through the original sensor driver and DATETIME service; the IMU adapter uses explicitly enabled live DeviceMotion samples, converts acceleration to g and angular rates to degrees/s, and expires samples after one second. Missing samples show unavailable in all three apps. POWER uses the browser Battery Status API only after explicit request; unsupported browsers show unavailable. Battery voltage and physical power source are unknown, not simulated. AIR exposes only the browser online/offline hint, not actual Internet reachability; WiFi scanning, SSID and RSSI are unavailable. Native AIR scanning is unchanged. No HTTP transport or public deployment. Physical sensor axes and browser permission behavior remain unqualified. No persistent ATUM installation, keyboard/gamepad or orientation qualification. LocalStorage is synchronous and origin-bound; it is not crash-durable disk storage or cross-chat persistence. The browser's audio lifecycle and physical touch/storage must be tested separately.

Acceptance gate: Node tests exercise all twenty-nine app launches, AIR online/offline fixtures, battery valid/zero/unavailable fixtures, IMU fixture roll and unavailable state, bounded allocator reuse/exhaustion and completion of the 31 original PERF cases, PocketCube world save and a fresh-module relaunch, FLAPPY and EVENTTX touch, the original IPC receiver queue payload and a deterministic RTC update and the original CONSOLE version command, original launcher tap, HELLO tap, TODO guest storage across fresh modules, non-silent original PCM delivery to a test sink, RGB565 equality and ATUM rejection of corrupt images. A controlled host double checks explicit audio-context recovery without losing the queued PCM counter. A real browser must verify sound, gestures, reload persistence, reset and focus handling. Do not mark this target accepted before these tests run.

Remaining: the other 2 of 31 apps (DOMOTICA and APPSTORE require asynchronous, explicitly configured HTTP transport), browser benchmark timing qualification, full RAITH computer contracts for input/audio/storage, hardware capability mapping, persistent ATUM package installation, browser automation and G8. The original Ubuntu tag remains the reference.

Protect the pixels.
