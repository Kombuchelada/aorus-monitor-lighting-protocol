#!/usr/bin/env python3
"""Checks the hand-written tables in PROTOCOL.md against vectors/protocol-vectors.txt.

    tools/check-tables.py

Reads the "fixed values" and "times by speed" tables and the effect list out of PROTOCOL.md
and compares every cell with the reports in the vectors. Exits 1 on the first difference.
Standard library only; it sends nothing anywhere.
"""
import importlib.util
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location("decode", ROOT / "tools" / "decode-vectors.py")
decode = importlib.util.module_from_spec(spec)
spec.loader.exec_module(decode)

BRIGHTNESS = [15, 20, 30, 40, 50, 60, 70, 80, 90, 100]


def table(text, first_header):
    """The rows of the Markdown table whose header starts with `first_header`."""
    lines = text.splitlines()
    start = next(i for i, line in enumerate(lines) if line.startswith(first_header))
    rows = []
    for line in lines[start + 2:]:
        if not line.startswith("|"):
            break
        rows.append([cell.strip() for cell in line.strip("|").split("|")])
    return rows


def number(cell):
    cell = cell.strip("`")
    return int(cell, 16) if cell.startswith("0x") else int(cell)


def main():
    text = (ROOT / "PROTOCOL.md").read_text()
    _, effects = decode.load()
    name_of = {display: name for name, display in decode.DISPLAY.items()}
    # (effect, speed) -> block, from the vectors taken at brightness level 4 with 12AB34.
    blocks = {(name, speed): block for name, speed, brightness, color, _, block, _ in effects
              if brightness == 4 and 1 <= speed <= 6 and color == "12AB34"}
    assert len(blocks) == 16 * 6, len(blocks)
    checked = 0

    def same(what, wrote, sent):
        nonlocal checked
        if wrote != sent:
            raise SystemExit(f"PROTOCOL.md says {what} is {wrote}; the vectors have {sent}")
        checked += 1

    listed = table(text, "| Effect | Mode | Uses color")
    assert len(listed) == 16, len(listed)
    for display, mode, uses_color, uses_speed, uses_brightness, _ in listed:
        name = name_of[display]
        by_speed = [blocks[name, speed] for speed in range(1, 7)]
        same(f"{display}'s mode", int(mode), by_speed[0]["mode"])
        varies = any(block != by_speed[0] for block in by_speed)
        same(f"whether {display} uses speed", uses_speed, "yes" if varies else "no")
        same(f"whether {display} uses brightness", uses_brightness, "yes" if by_speed[0]["max"] == 40 else "no")
        # Color: the chosen color is in the report for every effect but Scanner and Off. Which
        # of those the firmware shows can't be read from the bytes, so only "yes" is checked.
        if uses_color == "yes":
            same(f"{display}'s color 0", 0x12AB34, by_speed[0]["color0"])

    for display, level, color0, color1, parameters in table(text, "| Effect | max brightness"):
        block = blocks[name_of[display], 3]
        same(f"{display}'s max brightness", 40 if level == "level" else int(level), block["max"])
        same(f"{display}'s color 0", 0x12AB34 if color0.startswith("chosen") else number(color0), block["color0"])
        same(f"{display}'s color 1", number(color1), block["color1"])
        same(f"{display}'s parameters", [int(p) for p in parameters.split(",")],
             [block["param0"], block["param1"], block["param2"]])
        same(f"{display}'s parameter 3", 0, block["param3"])

    seen = set()
    for display_names, *cells in table(text, "| Effect | 1 (slowest)"):
        for display in display_names.split(", "):
            name = name_of[display]
            seen.add(name)
            first = cells[0]
            for speed, cell in enumerate(cells, start=1):
                wrote = [int(t) for t in (first if cell == "same" else cell).split(",")]
                block = blocks[name, speed]
                same(f"{display}'s times at speed {speed}", wrote, [block["time0"], block["time1"], block["time2"], block["time3"]])
    assert seen == set(decode.DISPLAY), sorted(set(decode.DISPLAY) - seen)

    levels = {brightness: block["max"] for name, speed, brightness, color, _, block, _ in effects
              if name == "staticColor" and speed == 3 and 1 <= brightness <= 10}
    same("the brightness levels", BRIGHTNESS, [levels[level] for level in range(1, 11)])
    listed_levels = "`" + ", ".join(str(level) for level in BRIGHTNESS) + "`"
    if listed_levels not in text:
        raise SystemExit(f"PROTOCOL.md doesn't list the brightness levels as {listed_levels}")

    print(f"PROTOCOL.md matches the vectors ({checked} values checked)")


if __name__ == "__main__":
    main()
