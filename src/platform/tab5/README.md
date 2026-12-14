# PocketOS Tab5 native first-light candidate

M5Stack Tab5 (ESP32-P4), 1280x720 landscape RGB565, real PocketOS Core and
Silk, touch, USB CONSOLE, 13 built-in apps (including SPECTACLE). The existing pinned RAITH
Tab5Framebuffer handles DSI scanout and PPA rotation. Core framebuffer,
rotation scratch and Core object are allocated in PSRAM. No P4 ATUM loader
exists in the pinned ATUM project: this is direct Arduino firmware boot,
not an ATUM BURNER acceptance claim. The Cardputer ADV ATUM target is unchanged.

## Build and flash

From the repository root, with PlatformIO and Git:
```sh
pio run -e tab5
pio run -e tab5 -t upload
pio device monitor -b 115200
```
Only flash after CI/build passes. Flashing replaces existing device firmware;
back up required data first. Use the vendor Tab5 download-mode procedure
if upload fails. No remote flashing or erase-all operation is performed.

## Physical first-light acceptance

- Serial: core init PASS, first RAITH RGB565 frame PASS, no reset loop.
- Silk startup, launcher, page swipes, open CORE/HELLO, swipe up to HOME.
- PULSE via swipe down; change theme; inspect VIDEO telemetry.
- Serial `app list`, `app launch FOUNTAIN`, `app launch LAUNCHER`.
- Check touch alignment and no display corruption; record actual FPS/heap.
- Report failure logs rather than assuming success from cross-compilation.

Audio, RIDDIM, persistent storage, Wi-Fi/radio, IMU and P4 ATUM
are separate future capability gates. Physical first-light smoke test passed; expanded catalogue acceptance remains pending.

## Frozen automated evidence — 2026-12-14

- Source: `ef494bf1c687a880f62831061dff6ad097288f7e`.
- [CI run](https://github.com/vincentteuben/PocketOS/actions/runs/49386663614): PASS.
- 12 apps, 454 host frames, lifecycle/touch/RGB565 region checks passed.
- Link report: static RAM 55,020 / 512,000 bytes (10.7%); app flash
  802,348 / 1,310,720 bytes (61.2%). Not a runtime PSRAM/stack measurement.
- [Firmware artifact](https://github.com/vincentteuben/PocketOS/actions/runs/49386663614/artifacts/16806248059), unexpired when recorded.
- Physical first-light photo confirms visible DSI output and launcher. Touch alignment, runtime heap and power remain untested.

## Physical first-light handoff — 2026-12-14
Vincent reported a passing smoke test and provided a photo of the 1280x720
launcher on the real Tab5. This is first-light evidence, not full touch,
performance, or app acceptance.

## SPECTACLE candidate
The original ten-chapter 720p Demo is integrated as a normal app. The show
staging surfaces and polar table live in PSRAM, are allocated on first frame,
and are released on app exit. Landscape output renders directly to Core's
framebuffer; the rotated case uses a separate PSRAM scaling buffer. AA3 is
selected; real FPS and runtime memory remain physical acceptance gates.
