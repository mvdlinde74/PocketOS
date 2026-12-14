# PocketOS Tab5 native first-light candidate

M5Stack Tab5 (ESP32-P4), 1280x720 landscape RGB565, real PocketOS Core and
Silk, touch, USB CONSOLE, 12 built-in apps. The existing pinned RAITH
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

Audio, RIDDIM, SPECTACLE, persistent storage, Wi-Fi/radio, IMU and P4 ATUM
are separate future capability gates. No physical qualification yet.
