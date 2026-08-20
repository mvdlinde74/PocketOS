# linux_sdl target

The Linux SDL target is the optional interactive desktop build.
It displays the exact Waveshare logical resolution: **368 x 448 RGB565**.

## Build and run

From the repository root:

```sh
sh build.sh sdl32
```

This is also the second stage of the no-argument root command: GTest and the
NULL cross-check must pass before SDL is built and launched.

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
- Left / Right or horizontal swipe: previous / next app
- top-edge swipe down / swipe up: open / close current-app quick actions
- I/J/K/L: simulated accelerometer tilt
- Esc / Q: close the simulator

The image boots through the staged status animation into `LAUNCHER` and includes
all 12 default apps. `VIDEO` exposes
theme and brightness quick actions; `LEVEL` exposes angle zeroing; `AIR`
exposes network scanning. `HELLO` remains available as the resource-rendering
sample.

The platform also maps the Linux system clock to RTC, free disk space to the
storage driver, stdout to serial logging, SDL queued audio to the audio driver,
and exposes a deterministic simulated Wi-Fi scan for the AIR demo app.
