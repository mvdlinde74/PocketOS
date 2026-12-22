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

## Editing the master in Amadine

1. Download/open `design/PocketOS_Icons.svg` in Amadine. All 36 symbols are
   editable strokes, not PNGs. Blue tiles, text labels and the white artboard
   are preview-only; the launcher still chooses the live theme colors.
2. Keep the 36 named icon groups (`RIDDIM`, `TIME`, etc.) and their original grid
   placement. Edit the vector path inside each group, not the group name,
   tile or label. Each group uses a local 24 × 24 grid and the reference
   stroke is 1.7 units, round caps/joins, no fill. Snap to whole grid units;
   the current freestanding renderer handles integer coordinates only.
3. Export SVG, preserving named groups and editable path geometry, without
   outlining strokes or flattening/scaling the groups into page coordinates.
   Replace the master in the working tree. Real Amadine iPad round-trip
   qualification is still required: the extractor rejects incompatible
   exports with an error instead of silently changing artwork.
4. From the repository root, regenerate and run FAST:

   ```sh
   python3 tools/extract_launcher_icons.py
   sh build.sh fast
   ```

FAST checks the generated file is byte-identical to extraction and runs the
extractor's unit tests, before compiling the native C++ suite. This catches
missing/duplicate IDs, unsupported path geometry and stale generated data.
The checked-in output makes cross builds independent of Python. The 1bpp
resource catalogue remains unchanged; it is a separate semantic fallback
for compact displays and not generated from these strokes.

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

The existing FreeSans 16px and 32px masks stay unchanged. Advance widths are
derived from the last nonzero alpha column with a 1px or 2px right sidebearing,
respectively. The 32px word space is 9px (16px remains 5px). Drawing and text
measurement share the same advance table, including Big at 2x scale.
This deliberately improves tracking throughout PocketOS, not just the launcher.
No font renderer, API, atlas dimensions or pixel data change. This is not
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
