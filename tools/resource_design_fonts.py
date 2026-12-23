"""Vector design-sheet entries for PocketOS's actual stored glyph resources.

The bitmap fonts use the canonical PocketOS SemiBold TTF; each
stored 2-bit sample is represented exactly by a filled, editable vector
rectangle, merged into compound paths by coverage level. The clock glyphs
are the original fixed-point contours, not a substitute system font.
"""
from pathlib import Path
import re
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape

FONT_DIR = Path("src/resources/fonts")
COVERAGE = {1: "0.3333333333333333", 2: "0.6666666666666667", 3: "1"}
CLOCK_SYMBOLS = "0123456789:-"


def array_body(source, name):
    """Read one named C++ array's initializer (without its dimensions)."""
    match = re.search(r"\b" + re.escape(name) + r"\s*\[[^\]]*\]\s*=\s*\{(.*?)\};",
                      source, re.S)
    if not match:
        raise ValueError(f"missing C++ array {name}")
    return match.group(1)


def cpp_text(path):
    return re.sub(r"//[^\n]*|/\*.*?\*/", "", path.read_text(encoding="utf-8"), flags=re.S)


def integer_array(source, name):
    body = array_body(source, name)
    values = []
    for token in body.strip().rstrip(",").split(","):
        token = token.strip()
        if not re.fullmatch(r"(?:0[bB][01]+|0[xX][0-9a-fA-F]+|[0-9]+)", token):
            raise ValueError(f"invalid literal in {name}: {token!r}")
        values.append(int(token, 0) if token.lower().startswith(("0b", "0x")) else int(token))
    return values


def descriptor_body(source, kind, name):
    match = re.search(r"\b" + kind + r"\s+" + re.escape(name) + r"\s*\{(.*?)\};",
                      source, re.S)
    if not match:
        raise ValueError(f"missing descriptor {name}")
    return match.group(1)


def decode_font(root, nominal_size):
    """Return [(codepoint, advance, exact 2bpp sample rows)] and cell dimensions."""
    name = f"font_freesans_2bpp_{nominal_size}px"
    source = cpp_text(root / FONT_DIR / (name + ".h"))
    advances = integer_array(source, name + "_sizes")
    values = integer_array(source, name + "_pixels")
    if any(not 0 <= v <= 255 for v in values):
        raise ValueError(f"{name}: packed bytes out of range")
    surface = descriptor_body(source, "PocketOSSurface", name + "_surface")
    surf = re.fullmatch(
        r"\s*PocketOSSurfaceFormat::Mask2Bpp\s*,\s*(\d+)\s*,\s*(\d+)\s*,"
        r"\s*sizeof\s*\(\s*" + name + r"_pixels\s*\)\s*,\s*" + name + r"_pixels\s*", surface)
    if not surf:
        raise ValueError(f"{name}: unsupported surface descriptor")
    atlas_w, atlas_h = map(int, surf.groups())
    descriptor = descriptor_body(source, "PocketOSFont", name)
    fields = [part.strip() for part in descriptor.split(",")]
    if len(fields) != 8 or fields[6:] != [name + "_sizes", "&" + name + "_surface"]:
        raise ValueError(f"{name}: unexpected font descriptor")
    first, last, columns, rows, width, height = (int(field, 0) for field in fields[:6])
    count = last - first + 1
    if not (0 <= first <= last <= 255 and columns > 0 and rows > 0 and width > 0 and height > 0
            and columns * rows == count == len(advances)
            and atlas_w == columns * width and atlas_h == rows * height
            and atlas_w * atlas_h == len(values) * 4
            and all(0 <= advance <= 255 for advance in advances)):
        raise ValueError(f"{name}: font dimensions, range, advances or atlas byte count do not match")
    glyphs = []
    for index, advance in enumerate(advances):
        cell_x = index % columns * width
        cell_y = index // columns * height
        samples = []
        for y in range(cell_y, cell_y + height):
            row = []
            for x in range(cell_x, cell_x + width):
                pixel = y * atlas_w + x
                row.append((values[pixel // 4] >> (6 - 2 * (pixel % 4))) & 3)
            samples.append(row)
        glyphs.append((first + index, advance, samples))
    return width, height, glyphs


def coverage_rectangles(samples, alpha):
    """Merge same-level horizontal runs vertically when their x bounds match."""
    if alpha not in COVERAGE:
        raise ValueError("coverage must be 1..3")
    width = len(samples[0]) if samples else 0
    active = {}
    rectangles = []
    for y, row in enumerate(samples):
        if len(row) != width or any(value not in (0, 1, 2, 3) for value in row):
            raise ValueError("invalid 2bpp row")
        runs = set()
        x = 0
        while x < width:
            if row[x] != alpha:
                x += 1
                continue
            start = x
            while x < width and row[x] == alpha:
                x += 1
            runs.add((start, x))
        for bounds in list(active):
            if bounds not in runs:
                rectangles.append((bounds[0], active.pop(bounds), bounds[1], y))
        for bounds in sorted(runs):
            if bounds not in active:
                active[bounds] = y
    for bounds, start_y in active.items():
        rectangles.append((bounds[0], start_y, bounds[1], len(samples)))
    return sorted(rectangles, key=lambda rect: (rect[1], rect[0], rect[3], rect[2]))


def glyph_paths(samples, identifier):
    paths = []
    for alpha, opacity in COVERAGE.items():
        rectangles = coverage_rectangles(samples, alpha)
        if rectangles:
            # One compound path per actual nonzero 2-bit coverage level.
            data = " ".join(f"M{x0} {y0} H{x1} V{y1} H{x0} Z" for x0, y0, x1, y1 in rectangles)
            paths.append(f'<path id="{identifier}-a{alpha}" fill="#000000" '
                         f'fill-opacity="{opacity}" d="{data}"/>')
    return "".join(paths)


def decode_glyph_markup(identifier, width, height, markup):
    """Inverse of canonical rectangle paths; arbitrary SVG editing is not an importer."""
    if width <= 0 or height <= 0:
        raise ValueError("invalid glyph cell dimensions")
    if "<!DOCTYPE" in markup.upper() or "<!ENTITY" in markup.upper():
        raise ValueError("unsupported SVG declaration")
    root = ET.fromstring("<g>" + markup + "</g>")
    samples = [[0] * width for _ in range(height)]
    levels = set()
    # Canonical paths have one explicitly closed integer rectangle per segment.
    rectangle = re.compile(r"M(\d+) (\d+) H(\d+) V(\d+) H(\d+) Z")
    for child in root:
        if child.tag == "title":
            continue
        if child.tag != "path" or len(child):
            raise ValueError("expected canonical glyph paths")
        alpha_match = re.fullmatch(re.escape(identifier) + r"-a([123])", child.get("id", ""))
        if not alpha_match:
            raise ValueError("invalid glyph coverage path ID")
        alpha = int(alpha_match.group(1))
        if (alpha in levels or child.get("fill") != "#000000"
                or child.get("fill-opacity") != COVERAGE[alpha]
                or set(child.attrib) != {"id", "fill", "fill-opacity", "d"}):
            raise ValueError("invalid glyph coverage path style or duplicate alpha level")
        levels.add(alpha)
        data = child.get("d", "")
        position = 0
        for match in rectangle.finditer(data):
            if data[position:match.start()] not in ("", " "):
                raise ValueError("unsupported canonical glyph geometry")
            x0, y0, x1, y1, back = map(int, match.groups())
            if not (x0 == back and 0 <= x0 < x1 <= width and 0 <= y0 < y1 <= height):
                raise ValueError("glyph rectangle outside cell bounds")
            for y in range(y0, y1):
                for x in range(x0, x1):
                    if samples[y][x]:
                        raise ValueError("overlapping glyph rectangles")
                    samples[y][x] = alpha
            position = match.end()
        if position != len(data) or not position:
            raise ValueError("empty or unsupported canonical glyph geometry")
    return samples


def rebuild_bitmap_atlas(entries, columns, rows):
    """Reconstruct packed row-major MSB-first bytes from canonical vector entries."""
    if columns <= 0 or rows <= 0 or len(entries) != columns * rows:
        raise ValueError("invalid atlas grid")
    width, height = entries[0][2:4]
    atlas_w, atlas_h = width * columns, height * rows
    if (atlas_w * atlas_h) % 4:
        raise ValueError("atlas does not pack into whole bytes")
    result = bytearray(atlas_w * atlas_h // 4)
    for index, (identifier, _label, w, h, markup) in enumerate(entries):
        if (w, h) != (width, height):
            raise ValueError("inconsistent glyph cell dimensions")
        samples = decode_glyph_markup(identifier, w, h, markup)
        cell_x, cell_y = index % columns * width, index // columns * height
        for y, row in enumerate(samples):
            for x, alpha in enumerate(row):
                pixel = (cell_y + y) * atlas_w + cell_x + x
                result[pixel // 4] |= alpha << (6 - 2 * (pixel % 4))
    return bytes(result)


def codepoint_label(codepoint, advance):
    if codepoint == 0x20:
        symbol = "SPACE"
    elif codepoint == 0x7F:
        symbol = "DEL"
    else:
        symbol = chr(codepoint)
    return f"{symbol} · U+{codepoint:04X} · adv {advance}"


def bitmap_entries(root, nominal_size, variant):
    width, height, glyphs = decode_font(root, nominal_size)
    entries = []
    for codepoint, advance, rows in glyphs:
        identifier = f"font-{variant}-u{codepoint:04x}"
        label = codepoint_label(codepoint, advance)
        # Blank space still gets its own labelled entry, without fake ink.
        markup = f"<title>{escape(label)}</title>" + glyph_paths(rows, identifier)
        entries.append((identifier, label, width, height, markup))
    return entries


def struct_entries(source, name, pattern):
    body = array_body(source, name)
    entry = re.compile(pattern)
    result = []
    pos = 0
    for match in entry.finditer(body):
        if not re.fullmatch(r"\s*" if not result else r"\s*,\s*", body[pos:match.start()]):
            raise ValueError(f"invalid {name} entries")
        result.append(match.groups())
        pos = match.end()
    if not result or not re.fullmatch(r"\s*,?\s*", body[pos:]):
        raise ValueError(f"invalid {name} array")
    return result


def decode_clock(root):
    source = cpp_text(root / FONT_DIR / "clock_outlines.h")
    points = [(int(x), int(y), move == "true") for x, y, move in
              struct_entries(source, "points", r"\{\s*(-?\d+)\s*,\s*(-?\d+)\s*,\s*(true|false)\s*\}")]
    glyphs = [tuple(map(int, row)) for row in
              struct_entries(source, "glyphs", r"\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}")]
    if len(glyphs) != len(CLOCK_SYMBOLS):
        raise ValueError("clock glyph catalogue must cover digits, colon and hyphen")
    cursor = 0
    result = []
    for symbol, (first, count, advance) in zip(CLOCK_SYMBOLS, glyphs):
        if first != cursor or count <= 0 or first + count > len(points) or advance <= 0:
            raise ValueError(f"clock glyph {symbol}: non-contiguous or invalid points")
        contour_points = points[first:first + count]
        if not contour_points[0][2]:
            raise ValueError(f"clock glyph {symbol}: missing initial moveto")
        start = None
        previous = None
        for x, y, move in contour_points:
            # Native cache uses 32 design units and puts the baseline at 26.
            if not (0 <= x <= advance * 256 and -26 * 256 <= y <= 6 * 256):
                raise ValueError(f"clock glyph {symbol}: points outside native cell")
            if move:
                if start is not None and previous != start:
                    raise ValueError(f"clock glyph {symbol}: open contour")
                start = (x, y)
            previous = (x, y)
        if previous != start:
            raise ValueError(f"clock glyph {symbol}: open final contour")
        result.append((symbol, advance, contour_points))
        cursor += count
    if cursor != len(points):
        raise ValueError("unused clock points")
    return result


def fixed_decimal(value):
    """Convert 1/256 units to exact, finite SVG decimal (no rounding)."""
    text = f"{value / 256:.8f}".rstrip("0").rstrip(".")
    return text if text not in ("-0", "") else "0"


def clock_entries(root):
    entries = []
    for symbol, advance, points in decode_clock(root):
        identifier = "font-clock-" + ({":": "colon", "-": "hyphen"}.get(symbol, symbol))
        label = f"{symbol} · adv {advance}"
        commands = []
        for x, y, move in points:
            if move and commands:
                commands.append("Z")
            commands.append(("M" if move else "L") + fixed_decimal(x) + " " + fixed_decimal(y + 26 * 256))
        commands.append("Z")
        path = " ".join(commands)
        markup = (f"<title>{escape(label)}</title>"
                  f'<path id="{identifier}-outline" fill="#000000" fill-rule="nonzero" d="{path}"/>')
        entries.append((identifier, label, advance, 32, markup))
    return entries


def font_sections(root):
    """Return [(section title, [(id, label, width, height, local SVG markup)])]."""
    return [
        ("PocketOS SemiBold Small · 16 px · actual 2bpp atlas", bitmap_entries(root, 16, "small")),
        ("PocketOS SemiBold Normal / Big · 32 px atlas (Big ×2) · actual 2bpp atlas", bitmap_entries(root, 32, "normal")),
        ("Clock · Roboto Regular · actual fixed-point outlines", clock_entries(root)),
    ]
