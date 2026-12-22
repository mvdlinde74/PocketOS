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

## FENIX scenes

The renderer draws one model per call. Larger scenes combine calls:

- **Several models, one depth buffer.** Clear depth with the first model, then
  set `config_t::clear_depth=false` for the others.
- **Small depth buffer.** Give `surface_t` the full `view_width`/`view_height`
  and an `origin_y`, and render the frame in horizontal bands. Every band can
  reuse the same depth storage: 800x480 needs 1.5 MB of depth at once, or
  96 KB in bands of 30 rows. Bands produce the same pixels as a full frame.
  Each band transforms the model again, so prefer few, tall bands.
- **Camera.** `camera_t::rotate` turns the camera; zero looks along +Z.
- **Light.** `config_t::light` points towards a light in world space and
  `ambient` sets the level in shadow. The default is the original headlight,
  which follows the camera.
- **Faster textures.** `perspective_step=8` divides once per eight pixels and
  interpolates in between. The default of 1 is exact.

Faces that share an edge leave no gap, provided that their shared vertices are
equal. A pixel centre exactly on the edge belongs to both faces, as before.

## Test

```sh
sh build.sh fast
build/fast/native_graphics /tmp/fenix.ppm
sh build.sh
./build/PocketOS
```

Open **FENIX** on the launcher (or console `app launch FENIX`). Team Dushi's rotating island is the opening scene on desktop, interactive
WASM, Android and native Tab5. Tap or use Activate to advance to the original
crown cube, then the RASTA/KEHMRA scene, then back to the island. Drag
horizontally to turn the island. Home/Back keep their existing meanings.
The original island is from [Michel's FENIX island commit](https://github.com/mvdlinde74/PocketOS/commit/984c531de1370d36863ffd1ae93c7ee392683310).
Its 48,000-pixel reusable depth band and mesh use roughly 310 KB of static
storage, placed in external RAM on native Tab5 via POCKETOS_LARGE_BSS.
Compact Cardputer ADV and Waveshare AMOLED profiles keep the cube/2D cycle;
the island remains disabled to protect their memory budgets.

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

### Single-core FENIX preparation and span writes

The island uses caller-owned, bounded projected-face scratch (one record per
source face, including a possible four-vertex near-clipped polygon). Each
model is transformed, projected and lit once per frame. The banded depth
buffer, source order, exact perspective samples and RGB565 shading remain
unchanged. Band rasterization skips projected faces outside that band. The
static sea-floor heights are reused; native pattern spans use aligned paired
pixel stores with odd-width/stride guards. The cube retains exact texel
sampling and reuses the last lit texel color. The additional projected scratch
is approximately 155 KiB, allocated with the island's existing static storage
(PSRAM on Tab5), not a new framebuffer or rendering task.

FAST checks the prepared path against the same independent RGB565 fixture as
the immediate renderer, and checks reverse band traversal, clipping, strided
guards and the 720x1280 island. Host timing is not physical Tab5 acceptance.
