# PocketOS build targets

Every directory below `src/platform/` is a self-contained **target**.

A target owns:

- its platform implementation (`pocket_os_platform_*.cpp`),
- `pocket_os_settings.h` (compile-time feature selection),
- its build entrypoint (`build.sh`, `platformio.ini`, or both),
- target-only dependencies.

With no arguments, the repository-root `build.sh` runs `a-shell_gtest` first
and starts the Waveshare PlatformIO build only after the tests pass. Explicit
target arguments still dispatch directly to one target; `sdl32` remains an
alias for `linux_sdl`.

## Current targets

### `linux_sdl`

Ubuntu desktop target. Builds and launches PocketOS in a native
**368×448 RGB565** SDL2 window. It supports mouse/finger touch, Left/Right
buttons, audio output/capture, RTC, host storage, stdout serial, simulated IMU
and simulated asynchronous network discovery. The launcher opens a dedicated
desktop terminal for serial/log output when one is available. SDL2 is loaded
dynamically, so SDL development headers are not required.

The SDL, GTest and Waveshare profiles enable the same 11-app catalogue with
`VIDEO` first. Left/Right buttons or horizontal swipes navigate apps; a downward
swipe opens quick actions where an app provides them.

### `a-shell_gtest`

Portable clang/WASI target. Builds the three relocatable libraries, executes
all unit tests, cross-checks the NULL target and reports LLVM coverage when the
coverage tools happen to be installed.

### `null`

Minimal deterministic host target. It has no hardware dependencies. VIDEO,
its telemetry service, THEME and SERIAL are enabled so the Core can boot and
render, while the default app set is reduced to `HELLO`. This target is expected
to remain buildable everywhere a C++17
compiler exists.

### `waveshare_esp32s3_1_8_superamoled`

Arduino/PlatformIO hardware target and second stage of the default test-gated
root pipeline. It boots the complete catalogue into the `VIDEO` app. Enter the
directory and run:

```sh
pio run -t upload
pio device monitor -e esp32s3
```

or from the repository root:

```sh
sh build.sh waveshare upload-monitor
```

## Future screenshot target

A screenshot target should use a simple **PPM (P6)** writer rather than PNG.
PPM is ideal here because it needs no external library: a tiny header followed
by raw RGB bytes is enough. A future target such as
`platform_800x480_ppm_dumper` can:

1. provide an 800×480 RGB565 framebuffer,
2. enable only VIDEO/THEME and the services its chosen app needs,
3. enable exactly one `POCKET_OS_APP_*` macro,
4. execute one frame,
5. convert RGB565 to RGB888 and write `screenshot.ppm`,
6. compare the result with a golden fixture or pixel/hash expectations.

No Core/GUI code has to know that the "display" is a file.
