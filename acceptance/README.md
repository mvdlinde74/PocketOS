# Foundation display/serial acceptance

Reconstructed from the supplied V1.1 RC1 acceptance sources. Five original
display profiles and the serial-only profile are restored, with CONSOLE
instead of REPL, current canonical source manifest and full 31-app linux_sdl
profile. The historic standalone example was integrated into HELLO; this
suite does not restore that separate example call. The native converter is
a test adapter, not hardware driver evidence.

Run from any directory: sh acceptance/build.sh (or sanitize).
Artifacts: build/acceptance/<mode>/*.pgm and *.ppm, decoded from the simulated
native buffers. Exact RGB primaries, bounds, boot, public registries,
script rendering and headless command availability are checked. Actual
panel, buttons, timings, and audio need physical acceptance.
