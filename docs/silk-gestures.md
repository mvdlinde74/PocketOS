# SILK gesture configuration / PULSE

Default system gestures (any screen position, outside PULSE):
- Down: PULSE (existing animated quick-action overlay, not an app)
- Up: HOME (LAUNCHER)
- Left: previous app (catalogue order, wrapping)
- Right: next app (catalogue order, wrapping)

Each direction is configurable at runtime through the existing service registry and console:
```
service set SILK swipe_down 2
service set SILK swipe_up 1
service set SILK swipe_left 3
service set SILK swipe_right 4
```
Values: 0 = pass through to app (disable system action), 1 = HOME, 2 = PULSE, 3 = previous, 4 = next. Unknown values pass through. Physical buttons are unchanged. While PULSE is open, up closes it and horizontal swipes navigate its pages, preserving existing overlay behavior. The existing per-app quick actions and Silk transitions are retained.

First implementation: runtime-only configuration; no persistence or graphical gesture editor yet. PULSE currently reuses CONTROLS, including its existing system and app pages; dedicated universal brightness/volume controls and compact display layout need separate acceptance. Global vertical swipes may compete with app scrolling; disabled mappings allow app handling. Gesture threshold remains 35 logical pixels. Verify every direction, remapping, disabled forwarding, overlay dismissal and small-screen behavior on each target.

## Titlebar visual refresh (2026-12-14)
Silk uses a 52-pixel bar filled with exactly the active theme's ThemeBackgroundLow, the same background slot used by the launcher. Text and status indicators use the active theme's foreground/muted/accent slots; the launcher crown retains its gold tint. No fixed dark override or separator. The centered application icon/name fits between the clock and unchanged status indicators. Titlebar toggle, fullscreen exclusion and gestures are unchanged. RIDDIM retains its dark workstation body independently of the global titlebar. Foundation regression covers light, dark, custom background colors, footprint and disabled behavior; visual/hardware qualification is separate.
