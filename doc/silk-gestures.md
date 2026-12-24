# SILK gesture configuration / PULSE

The authoritative gesture map, defaults, runtime registry values, target-specific
controls and acceptance rules now live in [CONTROLS.md](../CONTROLS.md).
The former horizontal previous/next-app gesture defaults are retired.

## Titlebar visual refresh (2026-12-14)
Silk uses a 52-pixel bar filled with exactly the active theme's ThemeBackgroundLow, the same background slot used by the launcher. Text and status indicators use the active theme's foreground/muted/accent slots; the launcher crown retains its gold tint. No fixed dark override or separator. The centered application icon/name fits between the clock and unchanged status indicators. Titlebar toggle, fullscreen exclusion and gestures are unchanged. RIDDIM retains its dark workstation body independently of the global titlebar. Foundation regression covers light, dark, custom background colors, footprint and disabled behavior; visual/hardware qualification is separate.

## Shell ownership and fast event tests

The Silk implementation, interface and pure input policy live together in
`src/silk/` (`silk.cpp`, `silk.h`, `silk_input.h`). Each PocketOS instance
embeds one non-copyable `Silk`. Silk owns its
interaction state: touch history, button counters, PULSE page and transition,
app transition, feedback, titlebar settings and notification data. Core owns the
active app, service registry, platform and animation scheduler. Core calls the
instance's `update`, `dispatch`, and `render`; existing internal platform hooks
forward to that instance. Boot handoff and app alerts use explicit Silk methods.
All sixteen event types enter `Silk::dispatch()`, which returns `Ignored`,
`Handled` (including modal interception), or `ExitHost`. Escape now uses
the same event entry as touch and queued navigation, with host-only exit
request handling. The active app callback has a single production caller.
Raw button counters and explicit host commands retain their existing semantics.
Internal diagnostic/acceptance code can inspect const `Silk::view()`; it cannot
mutate raw shell fields. Rendering caches remain shared implementation details.

`silk/silk_input.h` contains the bounded, allocation-free input recognizer and
pure non-overlay routing decision. It does not depend on Core internals, a
real device, rendering or a clock service. The release threshold and classification-then-DragEnd order are unchanged.
The routing policy gates vertical system actions on the initial bottom/top
10% of logical display rows; interior swipes go to the app.
The host boundary is still the internal PocketOS adapter; a separate host
interface and independent renderer are follow-up work, not required for the
pure input tests.

Run the isolated tests with:

    c++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -Isrc -Isrc/platform/linux_sdl tests/silk_input.cpp -o /tmp/silk-input
    /tmp/silk-input

The same test cases are registered in Foundation (normal/sanitizer and FAST
when available). They cover threshold boundaries, 1360 routing combinations and edge boundaries (including RIDDIM’s reserved vertical gestures),
boot, uint32 clock wrap, wide coordinates and 200,000 deterministic interleaved
gestures (600,000 samples). A two-instance integration test also drives 4,096
PULSE open/close events through real Silk dispatch and checks notification
ownership, boot/no-app guards and HOME routing. Dispatch integration tests
cover every event type, exact event payload/order, ignored events and redraw,
modal interception, lifecycle callbacks, host Escape, queued device Escape,
and touch samples through the real update path. This is host-side test evidence,
not physical hardware qualification.

## An app under an open PULSE

PULSE is opaque. While it is open and at rest, the active app still runs once
per frame, so its time, input, sensors and state go on, but its drawing calls
return at once (`Graphics::cover()`). A `draw_rgb565_frame` callback is not
called and counts as drawn; `copy_rgb565_frame` returns false. As soon as
PULSE starts to close, the app paints complete frames again. An app that
rasterizes on its own, as TIME does, can ask `context.hidden()` and skip that
work. Keep every other update in place.
