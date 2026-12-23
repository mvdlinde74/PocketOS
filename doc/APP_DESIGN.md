# PocketOS — application design sheets

**One OS. One style. Every device. One design per app.**

`src/apps/<app>/design.svg` is the canonical editable visual brief for that
app. Keep it with the C++ implementation, not in a second documentation or
asset tree. It is not a replacement for the compiled PocketGUI renderer.

## The sheet

- Typography: install [PocketOS SemiBold](../design/PocketOS-SemiBold.ttf). Use
  the explicit family `PocketOS SemiBold`, weight 600, in editable UI text;
  never substitute a generic family or synthetic bold. See [FONT.md](../design/FONT.md)
  for native font generation, license and exception assets.

- Identity: app name, icon and one category.
- Wireframes: distinct views and essential normal, loading, empty, unavailable,
  error and interaction states (only states that apply).
- Light and dark: use the shared [PocketOS design](../design/PocketOS_design.svg).
- Display adaptation: portrait, landscape and compact/XS; preserve aspect,
  legibility, focus contrast and touch/keyboard reachability.
- Navigation: route between views; note app-specific touch and key actions.
  [CONTROLS.md](../CONTROLS.md) remains authoritative for shared SILK actions.
- Hardware and service dependencies, and what happens when they are unavailable.
- PocketGUI elements, intended layout and transitions. Use native vector
  geometry and text, named groups and a viewBox; keep the file self-contained
  so it can be edited in Amadine or Inkscape. Do not embed screenshots as
  substitutes for editable artwork. No runtime SVG dependency follows.

## Design, implement, protect the pixels

1. **Eline / Lotti** design each complete app sheet first; protect the identity.
2. **Frank / CP** implement in the matching app directory, via PocketOS
   contracts/services, shared graphics and PocketGUI. Keep state local and
   source readable. Use ASCII diagrams when they genuinely explain a layout
   or data flow. Do not add a competing graphics or event path.
3. **SID** chooses unobtrusive sound feedback when useful; obey global mute and
   avoid a repeating tone for every telemetry refresh. SILK owns shared
   transitions; disabling animation must not disable live data.
4. **Bob / Jan** run hardware-free tests using the NULL profile and
   [graphical unit-test standard](GRAPHICS_TESTS.md), check the designed
   views, theme and layout states, and preserve independent expected pixels
   for deterministic primitives. A design sketch or successfully parsed SVG is
   not proof of exact full-screen pixel equality. Compare actual renders with
   the intended view and document remaining differences.
5. **Charaf / Koen** keep the tree clean: no temporary screenshots, caches,
   editor backups or build products in app directories. Keep documentation,
   tests and app changes together in a protected PR; run `sh build.sh fast`.
   Target CI and physical acceptance remain separate.

## System as the reference

The [System sheet](../src/apps/system/design.svg) brings original V1-inspired
diagnostic imagery into a single swipeable application. The installed service
and target capabilities determine its page list. A missing peripheral is not
the same as an implemented peripheral that is temporarily unavailable; e.g.
an empty SD slot can show No media, while an unsupported storage capability
has no card page.

Storage telemetry has explicit `total_mb` and `free_mb` keys (MiB, -1
unknown); the historical `mb` varies by backend and is not sufficient for a
fill percentage. Show unknown rather than inventing data. The memory display
describes PocketOS state usage and framebuffer, not all silicon RAM.

Legacy diagnostics remain addressable by ID during migration and advanced
actions remain available. HOME groups integrated diagnostic views under
System; non-diagnostic tools such as the waterpass and music workstation
remain separate.
