# PocketOS — Waveshare ESP32-S3-Touch-AMOLED-1.8 V1

Target `waveshare_amoled_18`: SH8601/FT3168 only, 368×448 native portrait
RGB565, 16 MiB flash, 8 MiB PSRAM. Shared Core/SILK/Launcher, theme, system
apps, animation, Fountain, Hello and USB Console. ATUM BURNER validates
and executes the pinned native RAITH BOOT v4 image. RAITH converts Core's
native framebuffer to wire RGB565; the port scans out in internal DMA stripes.
Two PSRAM framebuffers (329,728 bytes each), a 28-byte private RAITH wire
metadata tail, and PSRAM Core state.

Build and flash the V1 target:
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

## Time test on hardware

Time is available on the launcher; the PCF85063A is read through the shared
I2C bus. A valid running RTC is preserved. If the oscillator-stop flag or STOP
bit indicates a lost clock, initialize once to the local compilation timestamp;
no network sync is performed. If the clock cannot be read or remains invalid,
Time shows `--:--`. Check the first minute rollover and both themes, and power
cycle the board to confirm the clock is retained. See physical first-light result below; rollover and battery retention are pending.

## Acceptance
- ATUM-Ports and RAITH-Ports PRs must qualify before this port is accepted.
- Compile firmware; flash without erasing NVS; verify actual first light.
- Verify Launcher and touch at edges, HOME/PULSE/page gestures and rotations,
  light/dark theme, brightness, and run Hello/Fountain/Animation.
- Verify USB disconnect and reconnect, battery and USB-only power-cycle,
  and boot without card. Install a known card; check storage capacity and
  read-only external resource retrieval; confirm writes are rejected.
- ES8311 speaker/microphone, AXP2101 battery/charging, QMI8658 IMU are not enabled in the first-light candidate. No Wi-Fi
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


### Launcher follow-up
Owner hardware logs (2026-12-17): after boot approximately 13 FPS, then
5.7 FPS / 174 ms on Launcher. Core averages 133 ms (includes pacing and
input), wire conversion 16 ms, stripe copy 5.6 ms and SPI 18.3 ms.
The launcher had a single vector mask cache, so visible slots evicted each
other. This target now retains nine masks (about 57.6 KB more static RAM).
The previous candidate used an optional third PSRAM frame to compare exact wire pixels, bypass identical
presents, and submit only the bounding rectangle of changed pixels. A first
frame or orientation change always sends a complete frame. Without snapshot
allocation the prior damage-hint behavior remains. That candidate’s `PERF diff_us`
includes comparison and snapshot-copy overhead; `panel_frames=N/M` reports
actual scanouts versus logical presents in the interval. QSPI timing and
touch configuration are unchanged. Hardware results for these changes are recorded below.


### Filtered text cache
Owner hardware log after launcher/delta changes: 8.4 FPS / 119 ms idle,
90.2 ms core, 16.0 ms wire, 11.4 ms delta, zero SPI bytes and 0/18 panel
presents. This confirms exact idle scanout suppression; UI render/logic
remain the principal cost. Opt in to the existing filtered glyph cache with
64 entries (24x24 maximum alpha pixels each) to avoid re-filtering common
UI font heights. Native RGB565 results must be byte-identical with and without
the cache (test compares clipped strings, alternate fonts/colors and sizes
beyond the cache). Other targets keep their existing cache behavior.
The VIDEO log now also emits `draw_us` to distinguish app/Silk drawing from
the broader Core timings. Hardware results for this cache are recorded below.


### Fused RAITH scanout
Owner hardware log after filtered glyph cache: stable 16.1 FPS / 62 ms idle,
Core ~34.0 ms including draw ~28.3 ms, wire 16.0 ms, delta 11.4 ms, zero
panel scanouts (0/34). During interaction observed 12.6–14.4 logical FPS.
The earlier third PSRAM snapshot is now superseded by the RAITH target's
one-pass exact compare/convert of RGB565 pairs in its own wire buffer.
PocketOS validates the metadata rectangle and submits only the aligned
changed region. Force complete conversion and scanout on first frame and
orientation changes. `wire_delta_us` measures the fused stage, replacing
separate `wire_us` and `diff_us`. No frame skipping in Core; no API/contract
change and no QSPI overclock. Runtime improvement requires board validation.


### Physical Time first light — 2026-12-19
PASS (owner Vincent Teuben, on real V1 hardware): firmware from PocketOS
commit `4550ed3183544c3dfeb5702a8296de2f451a1d51` rendered fullscreen TIME
as 05:10, centered light digits on a black AMOLED panel. The photographed
serial console reported approximately 5.5–5.8 FPS and 155 ms draw time.
It also contained recurring Wire requestFrom I2C error -1; error-free
operation was not accepted. The owner photograph is retained as private
acceptance evidence, not embedded here. This confirms visible output, not
RTC accuracy/retention, every orientation or light theme on hardware.

I2C follow-up: the shared ATUM FT3168 driver latches TP_INT on GPIO21,
avoids idle polling and uses STOP-separated register reads; the RTC uses
the same read protocol. Host tests cover no idle transactions, contact
and release, short reads and register-write failure. No Wire errors are
silenced. Physical re-test: leave TIME idle through at least two minute
rollovers, check serial for I2C errors, test touch/drag/release and HOME,
switch themes and power-cycle. Record the result separately from CI.
