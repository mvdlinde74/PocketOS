# TODO
[ ] a boot "screen". This will be animation that shows the 64x64 image and below that 32x32 pixel icons of the drivers/images being started. There are faint when not starting, blue when starting and solid when started. When all services/drivers are started the bootlogo fill "fade" away.
[ ] the OS itself knows guestures: swipe left/right swipe up/down.
[ ] swipe from left/right right/to left will trigger button 1 or 2
[ ] swipe from top to bottom will show the "quick_action" screen
[ ] the quick action screen consists of round icons that can quickly be pressed (for instance reset for core or light/dark for video).
[ ] launcher is just a application that will show a grid of 2x3 icons. 
[ ] I love the old "ipod-touch" and android scrollable tables: just a white background, light grey panels that are rounded and centered content boxes with strings or a icon and a string.
[ ] PocketOS will have transition effects. When pressing a button or flicking a switch a animation is added. A animation is simple; it looks like a lerp function, and basicly tells the animation system what property should change in how much time.
[ ] Create a "hello world" application that just shows a button "Press Me". When pressed the applicatoin sends a "notification". When the notification is received, it will be shown in the center of the screen in a rounded bar. The notification fades after 5 seconds. When the quick_actions screen is pulled; the notification is visible beneath the quick actions.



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
