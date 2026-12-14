# Cardputer ADV / PocketOS SPECTACLE (candidate)

Target: M5Stack Cardputer ADV K132-ADV (ESP32-S3, 8 MB flash, no PSRAM).
Not the original Cardputer keyboard layout/controller. The existing pinned Demo
renderer is used without changing its ten chapters. The app is a normal
PocketOS native catalogue entry; launch and exit go through Core/Silk. The
ATUM native loader runs the real RAITH flat kernel. The RAITH pixel conversion
is in place to avoid an extra 64,800-byte framebuffer; the platform restores
native words before returning to Core. Host acceptance checks this alias path.

## Build and flash

On a machine with PlatformIO and Git, from a fresh PocketOS checkout:

```sh
pio run -e cardputer_adv
pio run -e cardputer_adv -t upload
pio device monitor -b 115200
```

If upload fails, follow M5Stack's official Cardputer ADV download-mode procedure.
This replaces the device firmware. Back up any existing firmware/data you need.
Do not erase flash or NVS merely to test. No remote flashing is performed.

Wait for the original Silk boot and PocketOS launcher. Press ENTER or SPACE to
start SPECTACLE; BACKSPACE returns to the launcher. ENTER again restarts the
show. USB CONSOLE fallback: `app launch SPECTACLE` / `app launch LAUNCHER`
with newline (115200). Keyboard controller register interface is ADV-specific;
hardware input is unqualified. The show loops every 120 seconds (10 x 12 s).
The candidate intentionally exposes only LAUNCHER and SPECTACLE, no sound,
network, storage apps or claims of full PocketOS parity. The 240x135 launcher
uses a compact tile without changing the existing desktop layout.

## Evidence and open gates

[CI workflow](https://github.com/vincentteuben/PocketOS/actions/workflows/cardputer-spectacle.yml):
cross-compile, host lifecycle tests, all ten distinct chapter frames, RAITH
in-place byte order, return/relaunch, firmware artifact. Only download artifacts
from a successful run. CI cannot prove hardware heap/stack headroom, LCD output,
keyboard or frame rate. Physical test: cold boot, launch, view every chapter,
return, launch again, verify no resets and record FPS/heap if measured.
No qualification claim until these gates pass.

References: [Demo](https://github.com/vincentteuben/Demo/tree/459c9fabc9bf0221f3f61367e2a2a23c059c7b6b),
[M5Stack ADV pin map](https://docs.m5stack.com/en/core/Cardputer-Adv),
[vendor keyboard mapping](https://github.com/m5stack/M5Cardputer/blob/master/src/utility/Keyboard/KeyboardReader/TCA8418.cpp).
