# PocketOS Design Language — launcher icons

Eline / Lotti design contract: rounded blue tile, centered monochrome vector,
name on the theme background. One 24-unit grid, 1.7-unit round stroke, consistent
optical margins. Keep the existing theme colors and app order.

`src/apps/launcher/vector_icons.h` is the canonical vector path catalogue
(33 symbols including home). Paths use absolute SVG M/L/Q/C/Z commands.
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
