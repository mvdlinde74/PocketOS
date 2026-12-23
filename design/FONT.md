# PocketOS SemiBold (the editable UI font)

Install [PocketOS-SemiBold.ttf](PocketOS-SemiBold.ttf) on each design workstation
or iPad (for Amadine: install the TTF through an iPadOS font manager, then
reopen the document). Version 1.001 was accepted on iPad in both Preview and Amadine. The legacy, typographic, full and PostScript names are all **PocketOS-SemiBold**. iFont displays the style as Regular because it is a single-face family; the actual outlines and weight class remain SemiBold (600). Remove the old font profile before installing v1.001.

In editable UI SVGs use explicit `font-family="PocketOS-SemiBold"` and
`font-weight="600"` (not generic sans-serif or a simulated bold face).
Keep text editable and preserve hierarchy through size, position, and color. Use explicit start coordinates rather than relying on SVG middle/end text anchors (Amadine imports those differently). Normalize flat app sheets with `python3 tools/normalize_app_design_typography.py` (Pillow with RAQM, authoring only). The resource caption generator uses nominal TTF advances without requiring extra FAST dependencies.
The app sheets, design master and resource master use this one static face.
The original crown/banner/boot wordmarks, archived Amadine documents and
fixed-point clock numeral artwork are separate assets and remain unchanged.

## Native resource source

The same TTF generates the two freestanding 2bpp ASCII atlases (16px and
32px, the latter scaled for Big). Existing C++ resource IDs, cell sizes, two-bit
coverage, baseline policy, spacing rule, and target memory costs are retained.
The native font renderer still uses compiled masks, not a TTF parser, and
existing font files retain their historical FreeSans-derived identifiers.
The resource master contains the actual packed pixels as editable vectors,
not a simulated smooth font. Rebuild the three resources together after a
font change:

```sh
python3 tools/generate_system_font_atlases.py
python3 tools/generate_resource_design.py --refresh
python3 tools/generate_system_font_atlases.py --check
sh build.sh fast
```

The reproducible generation host used Pillow 13.0.0 (FreeType 2.14.3);
outline generation used fontTools 4.61.1 and system FreeType 2.13.3.
Those are generation dependencies only, not PocketOS target/FAST dependencies.
Use a pinned generation host to avoid rasterizer version differences.
Linux SVG raster tests use the in-tree font via fontconfig, not a fallback.

## Origin and license

Derived from GNU FreeFont **FreeSans Regular**, release 20120503.
The modification subsets to UI-oriented Latin/Greek/Cyrillic and symbol
characters, strips upstream hinting while changing the outlines, and adds
38 units per 1000 UPM (centered). For example the H stem is 131 units,
between the upstream Regular (93) and Bold (150).
The font retains upstream advances, uses weight class 600, and has its own
family/style and unique PostScript name. The actual outline weight is not
merely a renamed FreeSans font. The current subset is not a claim of
full global script coverage.

Copyright 2002, 2003, 2005, 2008, 2009, 2010, 2012 GNU FreeFont contributors;
modifications 2026 PocketOS contributors. Individual upstream credits are in
the AUTHORS and CREDITS files in the original GNU FreeFont release linked below.
The derived font is distributed under GPL-3.0-or-later with the original
font embedding exception expressly retained (in the font name table).
See [GPL license](FONT-LICENSE.txt). This third-party font license is separate
from the repository's MIT software license.

Corresponding upstream source (FontForge files and build material):
<https://ftp.gnu.org/gnu/freefont/freefont-src-20120503.tar.gz>.
The exact input TTF is available in the original binary release:
<https://ftp.gnu.org/gnu/freefont/freefont-ttf-20120503.zip>.
Extract `freefont-20120503/FreeSans.ttf` (SHA-256
`c80858440d8fb618e0ac5ff6f16251dbfa6b3316f00f3cdd17d477297dd87b04`).
The modification source is [generate_pocketos_font.py](../tools/generate_pocketos_font.py).
Regenerate with:

```sh
python3 tools/generate_pocketos_font.py /path/to/FreeSans.ttf design/PocketOS-SemiBold.ttf
```

The font's outline and native masks have different sampling/spacing at small
sizes; exact layout on iPadOS and physical hardware needs device acceptance.
