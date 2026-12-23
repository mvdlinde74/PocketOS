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
The current compact catalogue also includes FENIX (original rotating crown
cube and native 2D engine demo); see [CONTROLS.md](../../../CONTROLS.md)
for its controls. The launcher uses four original square icons with captions below: one row
in landscape and a 2x2 grid in portrait. Keyboard focus fills the entire
icon-and-caption background.
The ES8311 playback port accepts the existing 16kHz mono/stereo PCM sounds
and tones through Core's AUDIO contract with nonblocking I2S DMA. BMI270
raw acceleration and gyroscope feed ORIENT/VIDEO, including orientation lock;
the panel and Core logical stride rotate without reallocating the framebuffer.
SPECTACLE letterboxes in portrait in place. Compact title bars avoid four
unused large icon caches and retain a right-sized, pixel-identical crown cache. Microphone, network, storage apps
and full PocketOS parity are not claimed. Neither codec output nor IMU axis
direction is physically qualified yet. The initial serial readiness line
identifies each peripheral independently; failure leaves the launcher usable.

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

## Frozen automated evidence — 2026-12-14

- Tested source revision: `40c29ef3e9ff046b866b07a871b9fabe9feaeb36`.
- [Cardputer workflow run #3](https://github.com/vincentteuben/PocketOS/actions/runs/49190503454): PASS, including native cross-compile, host integration and artifact upload.
- Host: 2 apps, 10 distinct chapter frames, exit/relaunch, RAITH in-place RGB565 byte conversion, 120 presents.
- Link report: static RAM 201,972 / 327,680 bytes (61.6%); application flash 806,905 / 3,342,336 bytes (24.1%). This is not a measurement of runtime heap, stack or largest free block.
- [Firmware artifact 16707628780](https://github.com/vincentteuben/PocketOS/actions/runs/49190503454/artifacts/16707628780), ZIP SHA-256 `3c712d78a5e3e8dfe3a4d2d82ba45857b00519b7a75644c201ed7ed655b361e3`. Artifact retention and GitHub sign-in requirements apply.
- Static review of M5Stack's TCA8418 remapping and key map agrees with raw press IDs 65 (Backspace), 67 (Enter), 68 (Space). This is not physical keyboard acceptance.

### Physical handoff (Jan / Robert / Jeroen)

1. Confirm the device is the ADV variant before uploading; preserve any existing firmware/data needed.
2. Cold boot: verify Silk animation and launcher, with serial log at 115200 baud.
   Verify BMI270/ES8311 ready, boot chime, four square tiles, light/dark focus,
   horizontal and vertical movement, page wrap and launch/home chimes.
   Rotate through all four orientations, verify the focus stays on the same
   app, and verify orientation lock. Check the portrait SPECTACLE letterbox.
3. Enter/Space: launch SPECTACLE; verify all ten chapters and wrap at 120 seconds.
4. Backspace: return; relaunch twice and check for reset, corruption or allocation failure.
5. Record first-frame result, visible artifacts, FPS if measured, and actual heap/stack headroom. Do not equate static linker RAM with runtime free memory. For low-power work, record supply voltage/current and test conditions only when physically measured.

Audio and orientation physical qualification, power consumption and full application catalogue remain open. No automatic remote flash.

## RAITH-Ports dependency migration

The existing Demo Cardputer image builder is now imported from RAITH-Ports
`e33ec947f1d42eeda9ac65652f3b618b8b1b9451` (exact original Git blob 8ccc9de3ab34808e1dd3074d61b549c0a7d5b38f).
The original Demo graphics dependencies, ATUM-Ports revision, RAITH kernel
revision and BOOT v2 format are preserved. No new firmware acceptance is
inferred from this source migration. Downstream CI and physical tests remain
separate gates.
