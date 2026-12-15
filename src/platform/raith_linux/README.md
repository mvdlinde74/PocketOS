# PocketOS on RAITH Linux — candidate, not qualified

`sh build.sh raith-linux` builds and launches the original PocketOS catalogue on
the pinned RAITH Linux computer. The existing RAITH NULL adapter is shared, so
the core, application code, fonts, Silk and pixel algorithms are not copied or
replaced. The native ATUM v4 loader validates and executes the trusted
host-linked context trampoline; this is not yet a standalone relocated OS
image. A normal restart does not reinstall the image. PocketOS reset requests
recreate the virtual computer; application files live in a separate guest image.
Run from the root with Git, Clang, pkg-config and SDL3 development libraries (3.2.2 or newer).

`sh build.sh raith-linux test` runs two separate dummy SDL processes after one
install, exercises the original app catalogue and RGB565 comparison, and
checks the boot image hash. The existing offline NULL and SDL2 golden paths
remain unchanged. The test is not physical desktop, audio or long-run acceptance.

Network/HTTP are deliberately offline. Physical sensors, microphone and GPIO
are unavailable. No real network traffic. The original catalogue is still
compiled; unsupported functions cannot be qualified by launching an app.
Terminal stdin/stdout provide console I/O. IRIE is not a dependency.
Manual rotation, audio timing, persistent storage crash recovery, security,
all app features and full G8 acceptance remain open.

## G8 acceptance ledger

Automated (workflow must actually pass): exact original Silk golden via
the separate ATUM FLAME test; 31 catalogue launches on the hosted RAITH
target; RGB565 pixel comparison in landscape; HELLO touch path; PCM queue
acceptance without skipping unavailable dummy audio; guest storage read
before mutation in the second process; unchanged ATUM image and corrupted
image rejection. This does not certify screen readback or speaker output.

Manual Ubuntu acceptance (not yet executed):
- Confirm Silk and launcher appearance against the frozen original.
- Use real mouse, keyboard, touch and gamepad where available; verify all
  orientations and focus loss.
- Verify audible output without gaps; exercise volume and application audio.
- Exercise each application's functions, not merely its launch.
- Save state, close the process, restart and verify restored state.
- Request PocketOS reset; verify return to the launcher without reinstall.
- Run a prolonged session and check resource usage.
- Network, sensors, microphone and GPIO remain explicitly unsupported;
  qualify separately before advertising their functions as working.

## Memory diagnostics

`sh build.sh raith-linux sanitize` runs the full existing acceptance twice
with Clang ASan, UBSan, leak detection, symbols and frame pointers. The only
exception is UBSan's compiler-specific function metadata check in the ATUM
loader translation unit: a native BOOT trampoline is raw machine code with
no Clang metadata preceding its mapped entry. A local isolated mmap/trampoline
probe reproduced a sanitizer-only SEGV with that check on and returned 42
with it off. All other loader checks and all PocketOS checks remain active.
The optimized workflow still runs independently. No tests are skipped.

The diagnostics now keep -O2 in both optimized and instrumented executables.
CI additionally builds the same pinned SDL 3.2.2 with ASan in its C source,
logs each RAITH SDL resource-release boundary, and attempts a symbolized GDB
backtrace after a failed optimized run. That diagnostic rerun cannot convert
an earlier failure into a pass. SDL 3.2.0 failed with a heap-use-after-free in the S16-to-F32 audio conversion path. Upstream SDL 3.2.2 adds scratch allocation when gain differs from unity even with matching input/output formats. The version bump passed all three hosted modes in [build #12](https://github.com/vincentteuben/PocketOS/actions/runs/49073046571), including the independent PCM regression. All three hosted modes also passed on the frozen 889b0e0 revision in [build #33](https://github.com/vincentteuben/PocketOS/actions/runs/49171759394). This is automated qualification only, not physical audio acceptance.
See https://github.com/libsdl-org/SDL/releases/tag/release-3.2.2.

## Standalone audio regression

Run `sh tests/hosted_pcm.sh test` or `sh tests/hosted_pcm.sh sanitize`
from a checkout with Clang and SDL3 development libraries. The test verifies
S16 stereo to F32 mono gain conversion, variable PCM block sizes, volume
changes, dummy playback and buffer drain without loading ATUM or PocketOS.
The `sanitize-sdl` mode requires an ASan-instrumented SDL3 built using the
shared Clang runtime as in CI. It is not a test of physical speaker output.

## Ubuntu desktop follow-up

The hosted target enables RIDDIM and SPECTACLE. SPECTACLE builds the pinned
Demo desktop renderer with CMake and requires cmake and Python 3 in addition
to the existing tools. Its original 1280x720 RGB565 output matches the native profile L
PocketOS framebuffer; the Cardputer direct-render path is unchanged.
Resize/maximize and F10 fullscreen are host-only controls. Physical acceptance
of the new features is pending.

## Hosted keyboard and wide launcher

Escape in an application invokes its normal exit callback and returns
directly to HOME without opening PULSE. Escape on HOME exits the simulator
normally; if PULSE was explicitly opened on HOME, Escape dismisses it first. The wide launcher uses a centered compact grid, with
horizontal tile spacing matching its top clearance. Physical retest pending.

## Ubuntu function keys

F1 reset; F2 HOME; F3 PULSE toggle; F4 light/dark; F5 CONSOLE toggle
(reopens the previous app through its normal lifecycle; type commands in the
terminal); F6 FPS/process CPU/RSS overlay; F7 actual 1280x720 display PNG in
`build/screenshots/`; F8 rotate +90 degrees (locks automatic orientation);
F9 host audio mute/unmute; F10 fullscreen (replaces F11). Requires zlib headers
(`sudo apt install zlib1g-dev`). Windows now shares these bindings; the Windows host reads CPU time and working set through Win32 and writes a lossless PNG without an additional zlib DLL.
The SDL dummy checks key routing, not physical fullscreen behavior.

## Hosted screenshot artifacts

After both cold-start and restart acceptance, the Linux runner preserves the
same nine visual artifacts as the Windows runner: launcher, FOUNTAIN, HELLO,
SPECTACLE, RIDDIM pattern and mixer, resource preview, screenshot reference
(PPM), and the lossless F7 screenshot (PNG). The F7 image is verified against
the captured RGB565 pixels before being preserved. Each Linux CI mode uploads
its own artifact bundle; Windows uploads its frames alongside the executable.
These are automated guest-frame captures, not physical monitor readback.

## Native SVG splash (L / XL)
Install `inkscape` or `librsvg2-bin`, plus `fonts-freefont-ttf`, for the native-size official banner. The build exports the SVG at 80% of the framebuffer width and embeds RGB565 row runs; the settled splash does not scale a bitmap. The arrival and warp phases retain the original renderer. Missing tools produce an explicit fallback warning; set `POCKETOS_REQUIRE_NATIVE_BOOT=1` to fail instead. CI requires the native export.

## Fullscreen and reset

`sh build.sh raith-linux --fullscreen` or `sh build.sh raith-linux-xl --fullscreen` starts in fullscreen before the PocketOS boot animation. F10 toggles the host window; F1 resets PocketOS via ATUM and restores the current fullscreen state on the new RAITH window. Window recreation may briefly show the desktop. The same executable accepts `--fullscreen` directly from its build directory.
