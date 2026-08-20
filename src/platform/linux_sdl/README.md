# linux_sdl target

The Linux SDL target is the default PocketOS target on a desktop workstation.
It displays the exact Waveshare logical resolution: **368 x 448 RGB565**.

## Build and run

From the repository root:

```sh
sh build.sh
```

Build without launching:

```sh
sh build.sh linux_sdl --no-run
```

No SDL development headers are required. `platform_sdl.cpp` dynamically loads
SDL2 at runtime. On Ubuntu the only runtime package normally required is:

```sh
sudo apt install libsdl2-2.0-0
```

## Controls

- mouse / touchscreen: PocketOS touch
- Left / Right: hardware buttons
- I/J/K/L: simulated accelerometer tilt
- Esc / Q: close the simulator

The platform also maps the Linux system clock to RTC, free disk space to the
storage driver, stdout to serial logging, SDL queued audio to the audio driver,
and exposes a deterministic simulated Wi-Fi scan for the AIR demo app.
