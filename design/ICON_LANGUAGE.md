# PocketOS Design Language — launcher icons

Eline / Lotti design contract: rounded blue tile, centered monochrome vector,
name on the theme background. One 24-unit grid, 1.7-unit round stroke, consistent
optical margins. Keep the existing theme colors and app order.

`PocketOS_Icons.svg` is the editable master for all 36 current vector
symbols, including home. The checked-in generated catalogue
(`src/apps/launcher/vector_icon_paths.inc`) is included by
`src/apps/launcher/vector_icons.h`. Paths use absolute SVG M/L/Q/C/Z
commands. No SVG/XML parser, Python dependency or extra buffers enter the
runtime.
Groveguard uses a seedling; RIDDIM a step sequencer; the other apps have distinct
symbols. The common launcher rasterizes at the final output size using a
4bpp mask and 2x2 coverage sampling. The scratch buffer is bounded to 7200 bytes
of pixel storage. No heap or framebuffer ABI change. Small displays, unknown IDs
and the compact Spectacle launcher retain their bitmap fallback.

KEHMRA is presently linked through Spectacle/Cardputer rather than the common
freestanding GUI build. This portable path renderer avoids introducing that
dependency into all targets; the same path catalogue can later be consumed
by KEHMRA. It is not a KEHMRA runtime integration.

Display acceptance checks catalogue coverage, distinct masks, partial alpha,
transparent borders and bounds at three output sizes. Visual and performance
acceptance on hardware remain separate.

## PocketOS Resource Master — editing in Amadine

The existing `design/PocketOS_Icons.svg` is now the entire visual system
resource sheet. Black symbols are loose paths on one white artboard, without
per-icon tiles. Sections contain:

- The 36 editable launcher paths (24-unit grid, 1.7 stroke).
- All 19 native 1bpp 32×32 semantic masks, represented by exact filled vectors.
- The six actual light and six actual dark RGB565 defaults. Labels show
  expanded device hex and the packed RGB565 value.
- Both PocketOS SemiBold 2bpp atlases: 96 characters each, including space/DEL and
  original advances. Big uses the Normal 32px atlas at 2×.
- The 12 native clock outlines (Roboto; existing 1/256-unit geometry).
- The canonical and native crowns, RGB565 crown texture, and both full and
  compact boot wordmarks.

The bitmap fonts and raster-only images use exact editable vector pixel runs;
they are not invented smooth FreeSans/Bézier re-tracings. Only the original
clock/crown sources and launcher symbols contain native vector outlines.
This is the built-in visual system catalogue, not audio, dynamic textures,
external resources, or app-owned game art.

The launcher remains SVG-authored. Keep named groups (`RIDDIM`, `TIME`, etc.),
local integer geometry, black/unfilled 1.7-unit round strokes and original
24-unit grid. Export SVG without flattening the group transforms or outlining
strokes. Regenerate the C++ table:

```sh
python3 tools/extract_launcher_icons.py
sh build.sh fast
```

All other sections currently mirror the native resource tables. Their shapes
can be edited in Amadine as proposals, but arbitrary edits are not yet
automatically imported into the runtime tables. The strict conversion helpers
prove the bitmap masks/glyphs can reproduce the exact packed data and swatches
reproduce RGB565; the inverse of an arbitrary editor export is not yet a
general asset compiler. FAST refuses stale native reference geometry rather
than silently discarding edits. To refresh after an intentional native asset
change, explicitly run:

```sh
python3 tools/generate_resource_design.py --refresh
sh build.sh fast
```

Refresh rebuilds the reference sections from native sources, keeping the
launcher paths. It overwrites reference-only edits; preserve any design draft
separately before refreshing. Physical Amadine round-trip remains to be tested.
There is no new runtime XML parser, memory requirement or cross-build Python
dependency; the native resource headers and 1bpp fallbacks remain unchanged.

## Mask reuse

Hosted SDL, RAITH Windows and RAITH Linux retain up to nine masks (one per
visible launcher slot). The key is the immutable icon path and physical size;
page changes and resizes invalidate the affected slots. Theme and press color
changes reuse coverage. Each mask uses at most 7200 pixel bytes, so the
hosted cache has at most 64800 pixel bytes. Other targets keep one mask and
their previous pixel RAM budget. The acceptance harness checks cache hits,
byte-identical masks, resize/page invalidation and fallback behavior.
On-device frame-time improvements still require measurement.

## Native launcher review artifacts

The display matrix renders the real launcher and Silk callbacks in light and
dark mode on 448x368, 800x480 and 1280x800 color profiles. The existing
display-profiles-normal and display-profiles-sanitize artifacts include
`launcher_*_light.ppm` and `launcher_*_dark.ppm`. Checks cover pixel-identical
redraws, forward/reverse page wrapping, invalid coordinates, empty final-page
slots and theme changes. These are native framebuffer captures, not SVG mockups.
Visual signoff and physical-device performance still require human review.

## System typography

The PocketOS SemiBold 16px and 32px masks are generated from the canonical TTF (see [FONT.md](FONT.md)). Advance widths are
derived from the last nonzero alpha column with a 1px or 2px right sidebearing,
respectively. The 32px word space is 9px (16px remains 5px). Drawing and text
measurement share the same advance table, including Big at 2x scale.
This deliberately improves tracking throughout PocketOS, not just the launcher.
The font renderer, API, and atlas dimensions are unchanged; SemiBold replaces the glyph pixels and advance metrics. This is not
pair-specific kerning. Foundation tests check all glyph bounds and actual
rendered inter-letter space. Visual acceptance on hardware remains separate.

## Compact color displays

320x240 is now a native display acceptance profile. The launcher reserves
three rows for displays with at least 240 pixels below the top bar, and
two rows from 125 pixels. The compact profile therefore displays six apps
per page, leaving room for the name and a vector icon instead of squeezing
nine cells into the screen. The rasterizer accepts sizes down to 24px;
the dedicated compact Spectacle layout and sub-24px bitmap fallback remain.
Acceptance exercises all vector symbols at 24, 31, 40, 73 and 115 pixels
and captures both themes on the compact profile. Physical review remains open.

## Page navigation through Silk

Global swipe bindings are intentionally left unchanged. Silk handles those
before forwarding an event to the active app, so default gestures cannot
be relied upon for launcher pagination. The existing footer dots are now
touch controls: direct selection for up to five pages, previous/next on the
outer two dots for larger catalogues. Dot centers and hit regions share
the same layout geometry; taps outside the control are ignored. The compact
Spectacle tile also rejects taps outside its actual horizontal bounds.
The native display matrix exercises each page using real Silk dispatch and
checks the distinct page framebuffers without switching apps.

## Narrow landscape pagination

The 240x160 reference profile uses a single row and ten direct page dots.
Each visible dot selects exactly its page (at least 18px horizontal hit
region). On narrower screens, such as 160x128, the footer uses explicit
previous/next arrows with a page indicator. Both directions wrap, and the
center indicator is not an action. This supersedes the earlier compressed
five-dot navigation for larger page counts. The native matrix covers both
layouts and exercises every page through Silk without changing global swipes.
Physical touch ergonomics remain to be verified.

## Horizontal gestures (current policy)

HOME and PULSE retain their horizontal pagination. Within applications,
horizontal swipes are forwarded to the app by default; Silk no longer offers
global previous/next app swipe actions, including legacy values 3 and 4.
HOME and PULSE vertical gestures and explicit hardware/console navigation
remain available. This supersedes earlier notes on global app-switch swipes.
