#!/usr/bin/env python3
"""Writes port/gs/shared/text_pictures_eu_data.h: tools/make_text_pictures.py for the European disc (Lux Antiqua).
Committed: building the port needs neither the disc nor Pillow, only changing the words does.

    python tools-eu/make_text_pictures_eu.py --pal <EUROPE.chd>

Needs Pillow, and eu-discread (README.md). The disc is only read. Of each picture the header has a hash, never its
texels: the words below are the short labels its pictures show, typed from them as they are (the disc's own slips
too), and the letters are drawn from the port's Mincho (IPA Font License, third_party/ipa-fonts/).

Each language's menu/menu.tmx has the menu's 21 buttons (256 x 64) at its own blocks, and a sheet of button hints
(512 x 512). A button is known by the hash of its whole picture; the ones that are the USA's pictures are left to its
table. The hints' sheet is often sent to the renderer only in part (docs-eu/INVENTARIO_PAL.md, P6), so each of its
words has a hash of its own, of the indices in the word's region.
"""

import argparse
import struct
import sys
from pathlib import Path

from eudisc import DEFAULT_READER, REPO, Disc

sys.path.insert(0, str(REPO / "tools"))
import make_text_pictures as usa  # noqa: E402

OUT = REPO / "port" / "gs" / "shared" / "text_pictures_eu_data.h"
USA_DATA = REPO / "port" / "gs" / "shared" / "text_pictures_data.h"
LANGUAGES = ["ENG", "FRA", "GER", "ITA", "SPA"]
BUTTON = (0, 10, 256, 56)  # (a button's word: region, and the capitals' rows below)
CAP_TOP, BASELINE = 22, 42


def numbered(first, words, last=None):
    out = {first + i: w for i, w in enumerate(words)}
    if last is not None:
        out[last[0]] = last[1]
    return out


# {language: {block: word}}
BUTTONS = {
    "ENG": numbered(11, ["Load", "Quit", "Load Data", "Settings", "Button Config", "Buy", "Upgrade", "Repair", "Sell",
                         "Receive", "Item", "Save Data", "Brightness", "Magic", "Equipment", "Status", "Keys",
                         "Diary", "Arrange", "System"], (35, "Swap")),
    "FRA": numbered(1, ["Ech.", "Clés", "Upg.", "Cadre", "Ven.", "Statut", "Système", "Sauve data", "Magie",
                        "Charge", "Charge data", "Arrête", "Rec.", "Rep.", "Journal", "Article", "Equipement", "Ach.",
                        "touche Config", "Eclat", "Arrange"]),
    "GER": numbered(1, ["Tauschen", "Schlüssel", "Aufwerten", "Einstellung", "Verkaufen", "Status", "System",
                        "Daten speichern", "Magie", "Ladung", "Daten laden", "Quit", "Erhalten", "Reparatur",
                        "Tagebuch", "Teile", "Ausrüstung", "Kaufen", "Helligkeit", "Einrichten"],
                    (39, "Taste Konfig")),
    "ITA": numbered(1, ["Cambia", "Chiavi", "Migliora", "Valori definiti", "Vendi", "Stato", "Sistema",
                        "Salvaguarda Dati", "Magico", "Caricamento", "Carica Dati", "Esci", "Ricevi", "Ripara",
                        "Agenda", "Articolo", "Equipaggio", "Compra", "Tasto Config", "Chiarezza", "Preparazione"]),
    "SPA": numbered(1, ["Cambiar", "Teclas", "Actualizar", "Settings", "Vende", "Status", "Sistema", "Grabar data",
                        "Magia", "Cargar", "Cargar data", "Abandonar", "Recibir", "Repara", "Diario", "Pieza",
                        "Equipo", "Compra", "Luminosidad", "Arreglar"], (39, "Botón Config")),
}

# {language: the hints' words by column, each column's from its top row down}
HINTS = {
    "ENG": (["Back", "Back", "Status", "Low", "List"], ["Hide/Show", "Select", "Verify", "High", "Next Page"],
            ["Back", "Keys", "Items"]),
    "FRA": (["Arrière", "Arrière", "Statut", "Bas", "Liste"],
            ["Cache/Vue", "Sélectione", "Vérifie", "Haut", "Autre page"], ["Arrière", "Clés", "Articles"]),
    "GER": (["Zurück", "Zurück", "Zustand", "Niedrig", "Liste"],
            ["Hide/Show", "Auswahl", "Bestätigen", "Hoch", "Next Page"], ["Zurück", "SchlüsselStatut", "Artikel"]),
    "ITA": (["Indietro", "Indietro", "Stato", "Basso", "Lista"],
            ["Hide/Show", "Seleziona", "Verifica", "Alto", "Gira Pag."], ["Indietro", "Chiavi", "Articoli"]),
    "SPA": (["Atrás", "Atrás", "Status", "Bajo", "Lista"],
            ["Esconder/Mostrar", "Select", "Verificar", "Alto", "Prox Pag"], ["Atrás", "Teclas", "Piezas"]),
}
# (from each colon to before the next column's buttons; the last column's to before the sheet's frame: the German
# disc's longest word ends past the USA's)
HINT_COLUMNS = ((88, 190), (215, 322), (343, 462))


def blocks(tmx):
    """{block: (width, height, indices)} of a .tmx's PSMT8 pictures"""
    out = {}
    block = 0
    while True:
        at = struct.unpack_from("<i", tmx, 16 + 16 * block)[0]
        if not 0 < at < len(tmx) - 64 or at % 16:
            return out
        tex0 = struct.unpack_from("<Q", tmx, at + 16)[0]
        if (tex0 >> 20) & 0x3F == 0x13:
            out[block] = usa.picture(tmx, block)
        block += 1


def region_hash(indices, width, box):
    x0, y0, x1, y1 = box
    return usa.fnv1a(b"".join(indices[y * width + x0:y * width + x1] for y in range(y0, y1)))


def usa_hashes():
    """the hashes of the USA table's pictures"""
    text = USA_DATA.read_text(encoding="utf-8")
    table = text[text.index("static const Picture pictures[]"):text.index("static const uint8_t coverage[]")]
    return {int(line.split(",")[2].strip().rstrip("ul"), 16)
            for line in table.splitlines() if line.startswith("    {")}


def usa_characters():
    """the characters the USA table has letters for"""
    text = USA_DATA.read_text(encoding="utf-8")
    table = text[text.index("static const Glyph glyphs[]"):text.index("static const Word words[]")]
    return {chr(int(line.strip()[1:].split(",")[0])) for line in table.splitlines() if line.startswith("    {")}


def c_text(word):
    """a C string of the word's Latin-1 bytes (each past ASCII an escape of its own string, so none runs on)"""
    out = ""
    for ch in word:
        if ord(ch) < 0x80:
            out += ch.replace("\\", "\\\\").replace('"', '\\"')
        else:
            out += f'\\x{ord(ch):02x}""'
    return '"' + out + '"'


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--pal", required=True)
    parser.add_argument("--reader", default=DEFAULT_READER)
    args = parser.parse_args()

    known = usa_hashes()
    buttons = {}  # hash -> (word, language, block)
    sheets = []   # (language, block, hash of the whole, [(word, box, cap top, baseline, region hash)])
    with Disc(args.pal, args.reader) as disc:
        for language in LANGUAGES:
            archive = f"\\DATA\\KF4_{language}.DAT"
            offset, size = disc.archive_members(archive)["menu/menu.tmx"]
            pictures = blocks(disc.read(archive, offset, size))
            found = {b for b, (w, h, _) in pictures.items() if (w, h) == (256, 64)}
            if found != set(BUTTONS[language]):
                sys.exit(f"{language}: the buttons are blocks {sorted(found)}")
            for block, word in BUTTONS[language].items():
                digest = usa.fnv1a(pictures[block][2])
                if digest in known:
                    continue
                if buttons.setdefault(digest, (word, language, block))[0] != word:
                    sys.exit(f"{language} block {block}: one picture, two words ({word}, {buttons[digest]})")
            hint_blocks = [b for b, (w, h, _) in pictures.items() if (w, h) == (512, 512)]
            if len(hint_blocks) != 1:
                sys.exit(f"{language}: {len(hint_blocks)} sheets of 512 x 512")
            width, _, indices = pictures[hint_blocks[0]]
            words = []
            for column, texts in enumerate(HINTS[language]):
                for row, text in enumerate(texts):
                    baseline = 88 + 32 * row
                    x0, x1 = HINT_COLUMNS[column]
                    box = (x0, baseline - 18, x1, baseline + 5)
                    words.append((":" + text, box, baseline - 13, baseline, region_hash(indices, width, box)))
            sheets.append((language, hint_blocks[0], usa.fnv1a(indices), words))

    characters = {c for word, _, _ in buttons.values() for c in word}
    characters |= {c for sheet in sheets for w in sheet[3] for c in w[0]}
    # every Latin letter and the accented small ones, for a translation's words (port/translation.h)
    characters |= set("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .,:;!?'()-/")
    # (and the capitals and Spanish marks the German, French and Spanish words may need)
    characters |= set("\xc0\xc1\xc4\xc9\xcd\xd1\xd3\xd6\xda\xdc\xbf\xa1")
    characters |= set("\xe0\xe8\xe9\xec\xf2\xf9\xe1\xed\xf3\xfa\xf1\xe7\xe4\xf6\xfc\xdf\xe2\xea\xee\xf4\xfb")
    added = characters - usa_characters()
    glyphs = usa.letters(str(usa.FONT), added)

    lines = [
        "// Generated by tools-eu/make_text_pictures_eu.py from IPA P Mincho (third_party/ipa-fonts/) and the European",
        "// disc's word pictures' hashes (Lux Antiqua): do not edit. text_pictures_data.h's table for that disc, its words in",
        "// Latin-1; only the letters that table has not are here.",
        "#pragma once",
        "",
        '#include "text_pictures_data.h"',
        "",
        "namespace pcr::text_pictures_data {",
        "",
        "static const Glyph european_glyphs[] = {",
    ]
    start = 0
    for ch, (left, top, w, h, advance, _) in glyphs.items():
        lines.append(f"    {{char({ord(ch)}), {left}, {top}, {w}, {h}, {advance}, {start}}}, // U+{ord(ch):04X}")
        start += w * h
    lines += ["};", "", "static const Word european_words[] = {"]
    word_hashes, pictures = [], []
    for digest, (word, language, block) in buttons.items():
        x0, y0, x1, y1 = BUTTON
        pictures.append((256, 64, digest, "Glow", len(word_hashes), 1, f"{language} block {block}"))
        lines.append(f"    {{{c_text(word)}, {x0}, {y0}, {x1}, {y1}, {CAP_TOP}, {BASELINE}, Align::Centre}},")
        word_hashes.append(0)
    first_sheet = len(pictures)
    for language, block, digest, words in sheets:
        pictures.append((512, 512, digest, "Plain", len(word_hashes), len(words), f"{language} block {block}"))
        for word, (x0, y0, x1, y1), cap_top, baseline, region in words:
            lines.append(f"    {{{c_text(word)}, {x0}, {y0}, {x1}, {y1}, {cap_top}, {baseline}, Align::Left}},")
            word_hashes.append(region)
    lines += ["};", "",
              "// each word's region's hash (FNV-1a of its indices, rows top down): the hints' words'; 0 a button's",
              "static const uint64_t european_word_hashes[] = {"]
    lines += [f"    {h:#018x}ull," for h in word_hashes]
    lines += ["};", "",
              f"// the buttons, then from {first_sheet} on the languages' sheets of hints",
              f"constexpr uint32_t european_first_sheet = {first_sheet};",
              "static const Picture european_pictures[] = {"]
    for width, height, digest, background, first, count, name in pictures:
        lines.append(f"    {{{width}, {height}, {digest:#018x}ull, Background::{background}, {first}, {count}}}, "
                     f"// {name}")
    lines += ["};", "", f"// each added letter's coverage ({start} bytes)",
              "static const uint8_t european_letter_coverage[] = {"]
    for ch, (_, _, w, h, _, data) in glyphs.items():
        if not data:
            continue
        lines.append(f"    // U+{ord(ch):04X}")
        for row in range(h):
            lines.append("    " + ",".join(str(b) for b in data[row * w:(row + 1) * w]) + ",")
    lines += ["};", "", "} // namespace pcr::text_pictures_data", ""]
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines))
    print(f"wrote {OUT}: {first_sheet} buttons, {len(sheets)} sheets of hints, {len(glyphs)} added letters")
    return 0


if __name__ == "__main__":
    sys.exit(main())
