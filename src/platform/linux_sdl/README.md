# linux_sdl target

The Linux SDL target is the interactive stage of the default PocketOS build.
It displays the exact Waveshare logical resolution: **368 x 448 RGB565**.

## Build and run

From the repository root:

```sh
sh build.sh
```

This first runs the complete `a-shell_gtest` pipeline and launches SDL only
after it passes. To build and launch SDL directly, use:

```sh
sh build.sh sdl32
```

Build without launching:

```sh
sh build.sh sdl32 --no-run
```

No SDL development headers are required. `platform_sdl.cpp` dynamically loads
SDL2 at runtime. On Ubuntu the only runtime package normally required is:

```sh
sudo apt install libsdl2-2.0-0
```

`build.sh` starts the SDL executable immediately and writes its output to
`build/PocketOS.log`. On Ubuntu it opens a `PocketOS Console` live-log window
with Zenity; a desktop terminal is only a secondary fallback. The build
terminal mirrors the log as the final fallback. These viewers do not own the
SDL process: closing one cannot delay, start or stop the simulator, and the
viewer is cleaned up when SDL exits.

## Controls

- mouse / touchscreen: PocketOS touch
- swipe down / swipe up: open / close VIDEO quick actions
- Left / Right: hardware buttons
- Right with the single VIDEO app: toggle quick actions
- I/J/K/L: simulated accelerometer tilt
- Esc / Q: close the simulator

The VIDEO quick-action panel exposes the THEME light/dark toggle and VIDEO
brightness slider. Brightness modulates the SDL RGB565 texture in the same path
used by the hardware platform callback.

The platform also maps the Linux system clock to RTC, free disk space to the
storage driver, stdout to serial logging, SDL queued audio to the audio driver,
and exposes a deterministic simulated Wi-Fi scan for the AIR demo app.
