# PocketOS on RAITH Linux — candidate, not qualified

`sh build.sh raith-linux` builds and launches the original PocketOS catalogue on
the pinned RAITH Linux computer. The existing RAITH NULL adapter is shared, so
the core, application code, fonts, Silk and pixel algorithms are not copied or
replaced. The native ATUM v4 loader validates and executes the trusted
host-linked context trampoline; this is not yet a standalone relocated OS
image. A normal restart does not reinstall the image. PocketOS reset requests
recreate the virtual computer; application files live in a separate guest image.
Run from the root with Git, Clang, pkg-config and SDL3 development libraries.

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
