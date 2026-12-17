# PocketOS — Waveshare ESP32-S3-Touch-AMOLED-1.8 V1

Target `waveshare_amoled_18`: SH8601/FT3168 only, 368×448 native portrait
RGB565, 16 MiB flash, 8 MiB PSRAM. Shared Core/SILK/Launcher, theme, system
apps, animation, Fountain, Hello and USB Console. ATUM BURNER validates
and executes the pinned native RAITH BOOT v4 image. RAITH converts Core's
native framebuffer to wire RGB565; the port scans out in internal DMA stripes.
Two PSRAM framebuffers (329,728 bytes each) and PSRAM Core state.

Build from the candidate branch:
```sh
pio run -e waveshare_amoled_18
pio run -e waveshare_amoled_18 -t upload
pio device monitor -b 115200
```

See [CONTROLS.md](../../../CONTROLS.md) for SILK gestures and USB Console.
Touch uses FT3168 coordinates with matching four-way logical orientation;
AMOLED brightness is a real panel command. USB console never delays boot
waiting for a connected monitor. SD is optional, mounted in 1-bit mode,
never formatted, and only exposed via the RAITH read-only filesystem and
resource provider; card removal/reinsertion requires reboot in this version.

## Acceptance
- ATUM-Ports and RAITH-Ports PRs must qualify before this port is accepted.
- Compile firmware; flash without erasing NVS; verify actual first light.
- Verify Launcher and touch at edges, HOME/PULSE/page gestures and rotations,
  light/dark theme, brightness, and run Hello/Fountain/Animation.
- Verify USB disconnect and reconnect, battery and USB-only power-cycle,
  and boot without card. Install a known card; check storage capacity and
  read-only external resource retrieval; confirm writes are rejected.
- ES8311 speaker/microphone, AXP2101 battery/charging, PCF85063 RTC and
  QMI8658 IMU are not enabled in the first-light candidate. No Wi-Fi
  capability is exposed yet. Alarm/RIDDIM/TODO are not bundled until their
  required writable storage, time and/or audio capabilities qualify.
- Physical results must be recorded separately from compile tests.

No automatic flash or formatting. No V2 support.

## Performance qualification
First physical PocketOS boot (owner photo, 2026-12-17): VIDEO reported 4.4 FPS
and 225.5 ms. This is baseline board evidence, not acceptance of subsequent
changes. The performance candidate uses an aligned pairwise RAITH RGB565
conversion, native portrait memcpy into DMA stripes, and aligned physical
damage rectangles (full redraw on first frame or orientation change).
The QSPI clock remains at 40 MHz; no unqualified overclock.

USB console emits nonblocking `PERF` diagnostics approximately every two
seconds while frames are presented: interval FPS, average Core+wait time,
RAITH wire conversion time, stripe copy time, and SPI transaction time in
microseconds per frame, plus bytes and stripe count. Compare the same VIDEO
screen, animation and launcher at portrait and rotated orientations. The
30 FPS goal is a target, not a measured result. Verify partial updates do not
leave stale pixels, especially after rotations, animation and page changes.
