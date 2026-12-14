# PocketOS Display and Design Standard

**Status:** Approved design proposal — 14 December 2026  
**Validation:** Exact thresholds and font sizes remain subject to hardware acceptance testing.

> ONE OS, ONE STYLE, EVERY DEVICE.

Brand slogan: **ONE OS** (red), **ONE STYLE** (yellow), **EVERY DEVICE** (green).

## 1. Pixel formats

Pixel format and display profile are independent. RASTA provides the foundation.

| Format | Bits/pixel | Colors | Application |
|---|---:|---|---|
| 1BPP | 1 | 2 | OLED, e-paper |
| 2BPP | 2 | 4 | Monochrome grayscale |
| 4BPP | 4 | 16 | Retro, low-memory |
| 8BPP | 8 | 256 | Indexed color |
| RGB565 | 16 | 65,536 | ESP32, Cardputer, Tab5 |
| RGB888 | 24 | 16.7 million | True color |
| RGBA8888 | 32 | 16.7 million + alpha | Desktop, WASM, tablets |

RGB565 is the default for embedded hardware. The table describes the intended design standard, not a claim that every target currently implements every format.

## 2. Display profiles

Select the profile using the shorter logical display dimension in pixels: `min(width, height)`. Rotation alone must not change the profile.

| Profile | Short edge | Example resolution | Target |
|---|---:|---|---|
| XXS | ≤64 px | 128 × 64 | OLED |
| XS | 65–159 px | 240 × 135 | Cardputer |
| S | 160–319 px | 320 × 240 | Small embedded displays |
| M | 320–599 px | 800 × 480 | Embedded / desktop |
| L | 600–899 px | 1280 × 720 | Tab5 |
| XL | ≥900 px | 1920 × 1080 | Desktop / iPad |

## 3. PocketGUI design tokens

All dimensions are in pixels. These are approved initial design values pending hardware validation.

| Element | XXS | XS | S | M | L | XL |
|---|---:|---:|---:|---:|---:|---:|
| Titlebar | 10 | 18 | 24 | 32 | 60 | 48 |
| Small font | 6 | 8 | 10 | 12 | 24 | 20 |
| Normal font | 8 | 10 | 12 | 16 | 30 | 24 |
| Large font | 10 | 14 | 18 | 24 | 48 | 40 |
| Launcher tile (square side) | 16 | 40 | 56 | 96 | 168 | 144 |
| Launcher icon | 10 | 26 | 36 | 62 | 108 | 92 |
| Tile gap | 4 | 6 | 8 | 12 | 24 | 20 |
| Corner radius | 0 | 6 | 8 | 16 | 27 | 24 |

L profile V2: 150% GUI scale at native resolution, approved for hardware testing. Other profiles are unchanged. Legacy widgets still require layout migration.

## 4. Visual consistency and launcher layout

- Square tiles, centered icons and app names below tiles.
- Fixed token sizes within each profile, independent of orientation.
- Dynamically fit the maximum number of rows and columns within available content space.
- Center and align the grid with consistent spacing; recompute pagination after layout changes.
- Rendering and input hit testing must share the same geometry.
- Light and dark themes use the same geometry.
- Cardputer uses the XS typography profile; preserve keyboard operation (Enter / Space).
- Monochrome displays preserve the same layout principles within their pixel and color limitations.

## 5. Architecture

```text
PocketOS Applications (Spectacle, Riddim, Launcher, Pulse)
                       |
PocketGUI (Widgets, Layout, Typography, Theme)
                       |
          Display Profile + Pixel Format
                       |
             RAITH (RASTA + KEHMRA)
                       |
          Display Contract / Hardware
```

Applications use the same API. PocketGUI owns dimensions and typography; themes own colors; RAITH handles rendering. Do not hardcode GUI dimensions in individual applications.

## 6. Acceptance criteria

- Verify each display profile at its representative resolution.
- Verify identical tile, icon and font sizes before and after rotation within a profile.
- Verify square tiles, alignment, pagination and input geometry in both orientations.
- Verify light/dark mode and monochrome legibility.
- Validate XS font readability and keyboard interaction on the physical Cardputer.
- Validate the proposed token values on actual target hardware before declaring implementation complete.

## Team design agreement

Eline — responsive layout and typography.  
Lotti — consistent visual identity across devices.  
Jeroen — embedded framebuffer memory and bandwidth awareness.  
Uncle Bob — centralized design tokens and acceptance tests.  
Charaf — archive and version the standard in the PocketOS repository.
