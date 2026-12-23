"""Generate PocketOS's launcher path catalogue from its editable SVG master.

Only the appearance-independent 24-unit path geometry is compiled into C++.
Unsupported geometry is rejected rather than approximated, flattened or rounded.
No runtime SVG parser, dependency, or target-specific code is needed.
"""
import argparse
from decimal import Decimal, InvalidOperation
from fractions import Fraction
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
MASTER = ROOT / "design/PocketOS_Icons.svg"
GENERATED = ROOT / "src/apps/launcher/vector_icon_paths.inc"
SVG = "{http://www.w3.org/2000/svg}"
GRID = 24
MAX_SOURCE = 2 * 1024 * 1024
MAX_PATH = 8192
# Stable application contract and output order; geometry lives only in the SVG.
ICON_IDS = tuple("""LAUNCHER GROVEGUARD SYSTEM CORE VIDEO INPUT AUDIO RIDDIM
STORAGE ALARM TIME LEVEL GYROACCEL ORIENTATION POWER AIR PERF REGISTRY LOG
APPMGR THEME ANIMATION FOUNTAIN CONSOLE HELLO RAM FULLSCREEN DOMOTICA APPSTORE
FLAPPY POCKETCUBE FENIX TODO EVENTTX EVENTRX SPECTACLE""".split())
NUMBER = r"[+-]?(?:[0-9]+(?:\.[0-9]*)?|\.[0-9]+)(?:[eE][+-]?[0-9]+)?"
TOKEN = re.compile(r"[A-Za-z]|" + NUMBER)
NUMBER_RE = re.compile(NUMBER)
COMMANDS = {"M": 2, "L": 2, "H": 1, "V": 1, "Q": 4, "T": 2,
            "C": 6, "S": 4, "Z": 0}
# Style statements that would affect geometry, clipping or visibility cannot
# be represented by the native monochrome, round-stroke launcher renderer.
SUPPORTED_PRESENTATION = {
    "fill", "stroke", "stroke-width", "stroke-linecap", "stroke-linejoin",
}
UNSUPPORTED_PRESENTATION = {
    "clip-path", "mask", "filter", "display", "visibility", "opacity",
    "fill-opacity", "stroke-opacity", "stroke-dasharray", "stroke-dashoffset",
    "vector-effect", "marker-start", "marker-mid", "marker-end", "transform",
}


def number(token):
    if not NUMBER_RE.fullmatch(token) or len(token) > 24:
        raise ValueError(f"invalid numeric token {token!r}")
    try:
        value = Decimal(token)
    except InvalidOperation as error:
        raise ValueError(f"invalid numeric token {token!r}") from error
    if abs(value) > 10000 or abs(value.as_tuple().exponent) > 16:
        raise ValueError(f"numeric token outside supported range: {token}")
    return Fraction(value)


def tokens(data):
    """Read SVG numbers (including exponent notation and adjacent signs)."""
    if len(data) > MAX_PATH:
        raise ValueError("path data too large")
    result = []
    end = 0
    for match in TOKEN.finditer(data):
        gap = data[end:match.start()]
        if not re.fullmatch(r"[\s,]*", gap) or gap.count(",") > 1:
            raise ValueError(f"invalid path syntax near {gap!r}")
        token = match.group()
        if "," in gap and (not result or result[-1].isalpha() or token.isalpha()):
            raise ValueError("unexpected comma in path")
        result.append(token)
        end = match.end()
    if data[end:].strip() or not result:
        raise ValueError("empty or malformed path")
    return result


def normalize_path(data):
    """Map SVG's supported syntax to absolute integer M/L/Q/C/Z commands."""
    parts = tokens(data)
    if parts[0] not in ("M", "m"):
        raise ValueError("path must start with M or m")
    zero = Fraction(0)
    current = start = (zero, zero)
    previous = ""
    last_control = None
    drawing = False
    output = []
    command = None
    i = 0
    while i < len(parts):
        if parts[i].isalpha():
            command = parts[i]
            i += 1
        if not command or command.upper() not in COMMANDS:
            raise ValueError(f"unsupported SVG command: {command or parts[i]}")
        op = command.upper()
        count = COMMANDS[op]
        if i + count > len(parts) or any(t.isalpha() for t in parts[i:i+count]):
            raise ValueError(f"incomplete {command} command")
        values = [number(t) for t in parts[i:i+count]]
        i += count
        relative = command.islower()

        def absolute(x, y):
            return ((x + current[0], y + current[1]) if relative else (x, y))

        def reflect():
            return (2*current[0] - last_control[0], 2*current[1] - last_control[1])

        points = []
        out_op = op
        if op == "Z":
            current = start
            command = None
        elif op == "H":
            points = [(values[0] + current[0] if relative else values[0], current[1])]
            out_op = "L"
        elif op == "V":
            points = [(current[0], values[0] + current[1] if relative else values[0])]
            out_op = "L"
        else:
            points = [absolute(x, y) for x, y in zip(values[::2], values[1::2])]
            if op == "S":
                points.insert(0, reflect() if previous in ("C", "S") else current)
                out_op = "C"
            elif op == "T":
                points.insert(0, reflect() if previous in ("Q", "T") else current)
                out_op = "Q"

        coords = [coordinate for pair in points for coordinate in pair]
        if any(c.denominator != 1 or not 0 <= c <= GRID for c in coords):
            raise ValueError("coordinates/control points must be whole numbers on the 0..24 grid")
        output.append(out_op + " ".join(str(int(c)) for c in coords))
        if points:
            current = points[-1]
        if op == "M":
            start = current
            # Repeated coordinate pairs after moveto are implicit lineto.
            command = "l" if relative else "L"
        else:
            drawing = True
        last_control = points[-2] if out_op in ("Q", "C") else None
        previous = op
    if not drawing:
        raise ValueError("path has no drawing commands")
    return " ".join(output)


def validate_placement(transform):
    """Group transform places the local grid on the sheet, not in the icon."""
    if not transform or not transform.strip():
        return
    matches = list(re.finditer(r"(translate|scale|matrix)\s*\(([^()]*)\)", transform))
    end = 0
    operations = []
    for m in matches:
        if not re.fullmatch(r"[\s,]*", transform[end:m.start()]):
            raise ValueError("unsupported icon group transform")
        values = [number(v) for v in re.split(r"[\s,]+", m.group(2).strip()) if v]
        kind = m.group(1)
        if kind == "translate":
            valid = len(values) in (1, 2)
        elif kind == "scale":
            valid = len(values) in (1, 2) and values[0] > 0 and values[-1] == values[0]
        else:
            valid = (len(values) == 6 and values[0] > 0 and
                     values[0] == values[3] and values[1] == values[2] == 0)
        if not valid:
            raise ValueError("icon group transform must preserve its square 24-unit local grid")
        operations.append(kind)
        end = m.end()
    if transform[end:].strip() or operations not in (
        ["translate"], ["scale"], ["translate", "scale"], ["scale", "translate"], ["matrix"]
    ):
        raise ValueError("unsupported icon group transform")


def presentation(element):
    """Extract supported inline presentation; CSS or visual effects are unsafe."""
    if element.get("class"):
        raise ValueError("CSS classes on icon geometry are unsupported; use inline attributes")
    properties = {key: element.get(key) for key in SUPPORTED_PRESENTATION if key in element.attrib}
    if any(key in element.attrib for key in UNSUPPORTED_PRESENTATION - {"transform"}):
        raise ValueError("unsupported clipping, visibility or stroke effect")
    for decl in element.get("style", "").split(";"):
        if not decl.strip():
            continue
        key, sep, value = decl.partition(":")
        if not sep or key.strip() not in SUPPORTED_PRESENTATION:
            raise ValueError(f"unsupported icon style: {decl.strip()}")
        properties[key.strip()] = value.strip()
    return properties


def validate_appearance(group_style, path):
    style = {**group_style, **presentation(path)}
    if style.get("fill", "black") != "none":
        raise ValueError("launcher symbols must use unfilled paths")
    stroke = style.get("stroke", "none").lower()
    if not (stroke in ("black", "white") or re.fullmatch(r"#(?:[0-9a-f]{3}|[0-9a-f]{6})", stroke)):
        raise ValueError("launcher symbols must use visible solid strokes (hex, white or black)")
    width = style.get("stroke-width", "1")
    if number(width) != Fraction(17, 10):
        raise ValueError("launcher stroke width must stay 1.7 in local units")
    if (style.get("stroke-linecap", "butt") != "round" or
            style.get("stroke-linejoin", "miter") != "round"):
        raise ValueError("launcher strokes must use round caps and joins")


def extract(svg_data):
    if len(svg_data) > MAX_SOURCE:
        raise ValueError("SVG master too large")
    if b"<!DOCTYPE" in svg_data.upper() or b"<!ENTITY" in svg_data.upper():
        raise ValueError("DTD and XML entities are not supported")
    try:
        # UTF-8 only; prevents hiding a DTD in a different encoding.
        root = ET.fromstring(svg_data.decode("utf-8-sig"))
    except (ET.ParseError, UnicodeError) as error:
        raise ValueError(f"invalid UTF-8 SVG: {error}") from error
    if root.tag != SVG + "svg":
        raise ValueError("expected an SVG root with the standard namespace")
    if root.get("transform"):
        raise ValueError("root transform is unsupported")
    root_style = presentation(root)
    # IDs must be unique globally, including decorations, and all known icon
    # IDs must be top-level groups. A hidden or accidentally nested icon fails.
    ids = set()
    for element in root.iter():
        if element.tag == SVG + "style":
            raise ValueError("SVG stylesheets are unsupported; use inline presentation")
        identifier = element.get("id")
        if identifier:
            if identifier in ids:
                raise ValueError(f"duplicate SVG ID: {identifier}")
            ids.add(identifier)

    icons = {}
    for group in root:
        identifier = group.get("id", "")
        if group.tag != SVG + "g":
            if identifier in ICON_IDS:
                raise ValueError(f"{identifier} must be a top-level SVG group")
            if group.tag == SVG + "path" and not identifier.startswith("preview-"):
                raise ValueError("root-level paths must be marked preview- or placed in an icon group")
            continue
        if identifier.startswith("preview-") or identifier == "resource-reference":
            continue
        if identifier not in ICON_IDS:
            raise ValueError(f"unknown top-level icon group: {identifier!r}")
        try:
            validate_placement(group.get("transform"))
            group_style = {**root_style, **presentation(group)}
            paths = []
            for child in group:
                if child.tag in (SVG + "title", SVG + "desc"):
                    continue
                if child.tag != SVG + "path" or len(child):
                    raise ValueError("icon groups must contain editable paths, not shapes or nested artwork")
                if child.get("transform"):
                    raise ValueError("path transform unsupported; apply to nodes before export")
                validate_appearance(group_style, child)
                paths.append(normalize_path(child.get("d", "")))
            if not paths:
                raise ValueError("empty icon group")
            merged = " ".join(paths)
            if len(merged) > MAX_PATH:
                raise ValueError("normalized icon path too large")
            icons[identifier] = merged
        except ValueError as error:
            raise ValueError(f"{identifier}: {error}") from error
    missing = [item for item in ICON_IDS if item not in icons]
    if missing:
        raise ValueError("missing icon groups: " + ", ".join(missing))
    return [(item, icons[item]) for item in ICON_IDS]


def generate(svg_data):
    lines = ["// Generated from design/PocketOS_Icons.svg; do not edit."]
    lines.extend(f'    {{"{identifier}", "{path}"}},' for identifier, path in extract(svg_data))
    return ("\n".join(lines) + "\n").encode("ascii")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=MASTER, help="editable SVG master")
    parser.add_argument("--output", type=Path, default=GENERATED, help="generated C++ include")
    parser.add_argument("--check", action="store_true", help="fail if generated file is not current; never write")
    args = parser.parse_args()
    try:
        if args.input.resolve() == args.output.resolve():
            raise ValueError("input and output must be distinct")
        with args.input.open("rb") as source:
            generated = generate(source.read(MAX_SOURCE + 1))
        if args.check:
            if not args.output.is_file() or args.output.read_bytes() != generated:
                raise ValueError("generated catalogue is stale; run python3 tools/extract_launcher_icons.py")
        elif not args.output.is_file() or args.output.read_bytes() != generated:
            args.output.write_bytes(generated)
    except (OSError, ValueError) as error:
        print(f"Launcher icons: {error}", file=sys.stderr)
        return 1
    print(f"Launcher icons | {len(ICON_IDS)} symbols | {'verified' if args.check else 'generated'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
