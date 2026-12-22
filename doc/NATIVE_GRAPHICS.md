# Native graphics engines — FENIX comes home

All native sources are pinned and vendored in [src/graphics](../src/graphics/README.md).
The original RGB565 framebuffer contract remains the integration boundary:
RASTA operates on native words, KEHMRA blends straight RGBA through a clipped
adapter, and FENIX writes native RGB565 with optional caller-provided depth.
No additional full-screen RGBA/depth allocations are needed for the demo.
PocketGUI uses the same bounded RASTA coverage/span kernel as native RASTA
and the same KEHMRA finite-chord subdivision as native KEHMRA. Its small
fixed-size masks and pair-store fast path remain; no per-widget heap or
framebuffer is introduced. Complete-frame apps can opt out of the redundant
black clear through the existing RGB565 compositor overload, with full damage
and preserved-clear bookkeeping. Partial renderers retain their black clear.

## Test

```sh
sh build.sh fast
build/fast/native_graphics /tmp/fenix.ppm
sh build.sh
./build/PocketOS
```

Open **FENIX** on the launcher (or console `app launch FENIX`). The original
crown cube rotates; tap or use Activate to switch to the native RASTA and
KEHMRA verification scene. Tap again to restore the cube. Home/Back keep
their existing meanings.

For native desktop RAITH use `sh build.sh raith-linux build`; for Tab5 use
`pio run -e tab5`; compact targets use `pio run -e cardputer_adv` or
`pio run -e waveshare_amoled_18`. For interactive WASM use `sh build.sh atum interactive`
with Clang/LLD installed. The initial browser profile includes 800x480 and
1600x960; physical performance must be measured independently.

The crown scene uses the original 12 faces/4096 RGB565 texels and validation
scene's Z flip and rotation rate; focal length is adjusted to frame the
cube comparably to the original screenshot. The headless test includes
complete hand-authored small RGB565 fixtures, canaries, clipping, depth
ordering, near-plane clipping with independent perspective-correct UV
fixtures, span acceleration, and animated crown/2D scenes at five sizes.
FAST also checks the actual app lifecycle via SILK and the RGB565 compositor
coverage/failure contract. Cardputer ADV and Waveshare AMOLED register FENIX
now. Their physical hardware performance and memory headroom still require
physical qualification. Text and runtime SVG parsing are not enabled in the
native KEHMRA path-only profile. Original RASTA and KEHMRA repositories and
Spectacle’s independently pinned Demo dependencies are not modified. FENIX
wireframe/normal-arrow debug modes are not included in this rendering profile.
