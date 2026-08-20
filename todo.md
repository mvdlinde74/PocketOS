# PocketOS TODO / completed architecture milestones

## Completed

- [x] Split monolithic OS into Core / drivers / services / apps / platforms.
- [x] Keep `src/main.cpp` intentionally tiny with one PocketOS include.
- [x] Build portable targets into `pocket_os.o`, `pocket_os_platform.o`, `pocket_os_apps.o`.
- [x] Move graphics algorithms into Core; platform VIDEO only supplies framebuffer + RGB565 blit.
- [x] Support packed 1BPP/2BPP/4BPP/8BPP masks and RGB565 image resources.
- [x] Select the generated 32px 2BPP font as the system default.
- [x] Keep readable 32×32 1BPP graphics tests.
- [x] Make A-Shell/WASI unit tests portable and stack-safe.
- [x] Make LLVM coverage optional on hosts that do not provide coverage tools.
- [x] Remove repository-root PlatformIO configuration.
- [x] Make root `build.sh` a target dispatcher only.
- [x] Make `linux_sdl` the default Ubuntu desktop target; keep `a-shell_gtest` as the explicit portable test target.
- [x] Add per-target `pocket_os_settings.h`.
- [x] Make driver registration target-selectable.
- [x] Make service registration target-selectable.
- [x] Make default app implementations target-selectable at compile time.
- [x] Add standalone NULL target build.
- [x] Add target-local PlatformIO project for Waveshare ESP32-S3 1.8" Super AMOLED.
- [x] Document future 800×480 dependency-free PPM screenshot target.

## Next useful targets

- [ ] `ppm_800x480` screenshot/golden-image target.
- [x] Linux SDL/window target at exact 368×448 with video, touch, buttons, audio, RTC, storage, serial and simulator inputs.
- [ ] Pure freestanding compiler/linker target with custom libc helpers.

## Quality

- [ ] Continue increasing branch coverage across GUI/shell/services.
- [ ] Add target-setting dependency validation (for example AIR → NETWORK service).
- [ ] Add explicit test that every documented target setting combination is valid.
- [x] Add `linux_sdl` as default Ubuntu target at exact 368x448 RGB565.
- [x] Linux SDL platform supports video blit, mouse/finger touch, hardware-button keys, audio output/capture, RTC, storage, serial, simulated IMU and simulated network scan.
- [x] Keep SDL below the VIDEO driver: Core Graphics remains the only rasterizer.
