# PocketOS on RAITH NULL

`sh build.sh raith-null` builds an offline native laboratory system on
Linux x86_64. Uses the pinned real ATUM native loader, RAITH NULL and the
unmodified 26-contract repository. The native v4 context trampoline calls
the host-linked PocketOS runtime; it is not an independent relocatable OS.

The original desktop catalogue (31 apps) is enabled. The adapter bridges
the old PocketOS platform ABI to the RAITH display, timer, touch, keyboard,
gamepad, audio, microphone, clock, sensors, power, console, RAM filesystem,
network/HTTP fixtures and system reset request. Acceleration converts m/s²
to g. Display damage is copied into real RAITH RGB565 storage, with
big-endian bytes and a fixed 800x480 physical display. No SDL. The smoke
test checks every presented frame against the native framebuffer in the
initial landscape orientation, launches all apps through the original
console parser, exercises HELLO touch, storage and HTTP, and captures
launcher, FOUNTAIN and HELLO. Native PERF timing is simulated, not a
performance measurement.

Limitations: contracts with no PocketOS consumer (e.g. Camera, GPIO,
Vibration, Socket, Random, Memory and Mouse) remain available in RAITH but
are not all wired into the old OS ABI. Network scan, POST/PUT, physical
audio, persistent app files, full reset lifecycle and rotated pixel
acceptance remain unqualified. The test only smoke-launches apps; it does
not prove each app feature. No real network or public TX.
