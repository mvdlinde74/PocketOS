# Native graphics engines — FENIX comes home

All native sources are pinned and vendored in [src/graphics](../src/graphics/README.md).
The original RGB565 framebuffer contract remains the integration boundary:
RASTA operates on native words, KEHMRA blends straight RGBA through a clipped
adapter, and FENIX writes native RGB565 with optional caller-provided depth.
No additional full-screen RGBA/depth allocations are needed for the demo.
The existing UI quality path remains unchanged; wholesale migration of
PocketGUI is a separate task, not part of this acceptance.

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
`pio run -e tab5`. For interactive WASM use `sh build.sh atum interactive`
with Clang/LLD installed. The initial browser profile includes 800x480 and
1600x960; physical performance must be measured independently.

The crown scene uses the original 12 faces/4096 RGB565 texels and validation
scene's Z flip and rotation rate; focal length is adjusted to frame the
cube comparably to the original screenshot. The headless test includes
complete hand-authored small RGB565 fixtures, canaries, clipping, depth
ordering, near-plane rejection, and animated crown/2D scenes at four sizes.
Compact hardware does not register FENIX yet; the engine remains available
as source. Text and runtime SVG parsing are not enabled in the native KEHMRA
path-only profile. Original RASTA and KEHMRA repositories are not modified.
