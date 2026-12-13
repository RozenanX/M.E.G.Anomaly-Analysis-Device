#!/usr/bin/env python3
"""Regenerate all Backrooms pixel fonts from the bundled TTF sources."""

from pathlib import Path
import subprocess
import sys


FIRMWARE = Path(__file__).resolve().parent.parent
MAIN = FIRMWARE / "main"
FONTS = FIRMWARE / "assets" / "fonts"
BAKER = FIRMWARE / "scripts" / "bake_pixel_font.py"
SOURCES = [MAIN / "backroom_ui.c", MAIN / "backroom_render.c", MAIN / "backroom_game.c"]


def bake(font: Path, size: int, line_height: int, baseline: int,
         name: str, output: Path, all_cjk: bool = False) -> None:
    command = [
        sys.executable, str(BAKER),
        "--font", str(font),
        "--size", str(size),
        "--line-height", str(line_height),
        "--baseline", str(baseline),
        "--name", name,
        "--output", str(output),
    ]
    for source in SOURCES:
        command.extend(["--chars-file", str(source)])
    if all_cjk:
        command.append("--all-cjk")
    subprocess.run(command, check=True)


def main() -> None:
    bake(FONTS / "GuanZhi-8px.ttf", 8, 10, 8,
         "br_font_body", MAIN / "backroom_font_body.c", all_cjk=True)
    bake(FONTS / "BoutiqueBitmap9x9_1.6.ttf", 9, 11, 9,
         "br_font_heading", MAIN / "backroom_font_heading.c")
    bake(FONTS / "BoutiqueBitmap9x9_Bold_1.6.ttf", 9, 11, 9,
         "br_font_strong", MAIN / "backroom_font_strong.c")


if __name__ == "__main__":
    main()
