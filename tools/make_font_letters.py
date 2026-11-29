#!/usr/bin/env python3
"""Draws the English letters of the game's fonts again from IPA Mincho, four times as fine, and writes them into
port/gs/shared/font_letters_data.h (committed: building the port needs no font, only changing the letters does).

    python3 tools/make_font_letters.py path/to/ipam.ttf [--preview out.png]

ipam.ttf is IPA Mincho (Fedora: the ipa-mincho-fonts package; elsewhere https://moji.or.jp/ipafont/). The letters it
makes are pictures of text, which the IPA Font License (third_party/ipa-fonts/) lets us ship as they are.

The game's half-width letters are 10 x 20 texel cells (message.c's glyph_sheets, kind 1): ASCII 0x20 + n at column
n % 50, row n / 50, from texel row 460 of the 512 x 512 sheet. In both fonts (font.tmr, menu/font.tmr) a capital stands
from cell row 3 to row 17 (the baseline under row 17) and a descender reaches row 19. Each letter here is drawn into a
cell SCALE times as large: its capitals as tall as the game's, on the same baseline, its advance centred in the cell
and narrowed to fit where it is wider.

The European font (Lux Antiqua) has Western European letters too, in its half-width cells and among its 20 x 20 ones:
they are written as a second table, known by their Latin-1 codes. Where a letter's accent would rise past the cell's
top, the letter is pressed down from there to its baseline, which stays.
"""
import argparse
import os
import sys

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "port", "gs", "shared", "font_letters_data.h")

SCALE = 4
CELL_W, CELL_H = 10 * SCALE, 20 * SCALE
CAP_TOP, BASELINE = 3 * SCALE, 18 * SCALE  # (rows: a capital's top, the row under its foot)
FIRST, LAST = 0x20, 0x7A  # (the game's cells past z hold no letters)
SUPERSAMPLE = 4  # (each letter drawn this much finer, then averaged: smooth edges)
# The game's letters are bold, about a fifth of a cell's width a stem: IPA Mincho's strokes thickened by this much of a
# game texel on each side
WEIGHT = 0.3
# Cells whose letter in the game is not the ASCII character's: the character drawn there instead
DRAWN_AS = {"'": "\u2019", "@": "\u2019", "`": "\u2018", "\\": "\uff3c"}
# The European font's letters past ASCII (port/platform/game_text.c)
EUROPEAN = "ßÁÀÄÂÇÉÈËÊÍÌÏÎÑÓÒÖÔÚÙÜÛáàäâçéèëêíìïîñóòöôúùüû¿¡"
HEADROOM = CELL_H  # (rows drawn above a European letter's cell, to see how far its accent rises)


def cap_height(font: ImageFont.FreeTypeFont) -> float:
    left, top, right, bottom = font.getbbox("H", anchor="ls")
    return float(-top)


def letter(font: ImageFont.FreeTypeFont, ch: str, headroom: int = 0) -> Image.Image:
    """One cell, coverage 0-255; with headroom (finer rows), what rises past the cell's top is pressed into it"""
    w, h = CELL_W * SUPERSAMPLE, (headroom + CELL_H) * SUPERSAMPLE
    advance = font.getlength(ch) + 2 * round(WEIGHT * SCALE * SUPERSAMPLE)
    squeeze = min(1.0, w / advance) if advance > 0 else 1.0
    wide = Image.new("L", (int(w / squeeze) + 2, h), 0)
    stroke = round(WEIGHT * SCALE * SUPERSAMPLE)
    ImageDraw.Draw(wide).text((wide.width / 2, (headroom + BASELINE) * SUPERSAMPLE), ch, font=font, fill=255,
                              anchor="ms", stroke_width=stroke, stroke_fill=255)
    cell = wide.resize((w, h), Image.LANCZOS) if squeeze < 1.0 else wide.crop(((wide.width - w) // 2, 0,
                                                                              (wide.width - w) // 2 + w, h))
    if headroom:
        cell = pressed(cell, headroom * SUPERSAMPLE, (headroom + BASELINE) * SUPERSAMPLE)
    return cell.resize((CELL_W, CELL_H), Image.BOX)


def pressed(drawn: Image.Image, top: int, baseline: int) -> Image.Image:
    """A drawing's rows from top down, what rises above top pressed into the rows from top to the baseline"""
    out = drawn.crop((0, top, drawn.width, drawn.height))
    box = drawn.getbbox()
    if box is not None and box[1] < top:
        upper = drawn.crop((0, box[1], drawn.width, baseline)).resize((drawn.width, baseline - top), Image.LANCZOS)
        out.paste(upper, (0, 0))
    return out


def table(rows: list, labels: list) -> list:
    """The letters' coverage as C initialisers, each under its label"""
    lines = []
    for label, cell in zip(labels, rows):
        data = cell.tobytes()
        lines.append(f"    {{ // {label}")
        for row in range(CELL_H):
            lines.append("        " + ",".join(str(b) for b in data[row * CELL_W:(row + 1) * CELL_W]) + ",")
        lines.append("    },")
    return lines


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("ttf")
    parser.add_argument("--preview", help="also write every letter as one PNG")
    args = parser.parse_args()

    probe = ImageFont.truetype(args.ttf, 1000)
    size = 1000 * (BASELINE - CAP_TOP) * SUPERSAMPLE / cap_height(probe)
    font = ImageFont.truetype(args.ttf, round(size))
    cells = [letter(font, DRAWN_AS.get(chr(c), chr(c))) for c in range(FIRST, LAST + 1)]

    lines = [
        "// Generated by tools/make_font_letters.py from IPA Mincho (third_party/ipa-fonts/): do not edit.",
        "// The game's fonts' English letters drawn again, " + str(SCALE) + " times as fine (port/gs/shared/font_sheet.h).",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        "namespace pcr::font_letters {",
        "",
        f"constexpr uint32_t scale = {SCALE};",
        f"constexpr uint32_t cell_width = {CELL_W}, cell_height = {CELL_H};",
        f"constexpr uint32_t first = {FIRST:#x}, count = {LAST - FIRST + 1};",
        "// each letter's coverage, 0 (none) to 255, its rows top down",
        f"static const uint8_t coverage[count][cell_width * cell_height] = {{",
    ]
    lines += table(cells, [repr(chr(c)) for c in range(FIRST, LAST + 1)])
    european = [letter(font, c, HEADROOM) for c in EUROPEAN]
    codes = ", ".join(f"{ord(c):#04x}" for c in EUROPEAN)
    lines += ["};", "",
              "// the European font's letters past ASCII, in the order of their Latin-1 codes here",
              f"constexpr uint32_t european_count = {len(EUROPEAN)};",
              f"static const uint8_t european_codes[european_count] = {{{codes}}};",
              "static const uint8_t european_coverage[european_count][cell_width * cell_height] = {"]
    lines += table(european, [f"U+{ord(c):04X}" for c in EUROPEAN])
    lines += ["};", "", "} // namespace pcr::font_letters", ""]
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print(f"wrote {OUT} ({len(cells)} letters, {CELL_W} x {CELL_H})")

    if args.preview:
        sheet = Image.new("L", (50 * CELL_W, 3 * CELL_H), 0)
        for n, cell in enumerate(cells):
            sheet.paste(cell, ((n % 50) * CELL_W, (n // 50) * CELL_H))
        for n, cell in enumerate(european):
            sheet.paste(cell, (n * CELL_W, 2 * CELL_H))
        sheet.save(args.preview)
    return 0


if __name__ == "__main__":
    sys.exit(main())
