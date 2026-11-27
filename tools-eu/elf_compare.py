#!/usr/bin/env python3
"""Compare the boot executables of King's Field IV's USA and European discs, function by function.

The functions are the USA executable's: their starts are decomp/config/symbol_addrs.txt's, the func_XXXXXXXX
names in decomp/src and the targets of its jal instructions. Each is looked for in the European .text at three
levels:

  exact      the same instruction words
  relocated  the same but for addresses: jump targets, lui/low halves of addresses in the program's range
             and gp-relative offsets
  addresses  as "constants", but every other value looks like an address the masking missed: added to or
             loaded through a register, and moved by a distance by which many data addresses moved
  constants  the same instructions and registers, with other immediate values
  changed    none of these: aligned with difflib between the neighbouring matches, with the share of the USA
             function's instructions that stay

Address masking is a heuristic, followed through a function's registers in a straight line. "relocated" means
equal under it, not proved equivalent: calls are checked against the function matches, data references are
compared apart. Nothing is disassembled into the report: it holds names, addresses, counts and immediate
values. It goes to out/ (ignored by git) and is not to be committed.

    python tools-eu/elf_compare.py --usa USA.iso --pal EUROPE.chd [--out out/eu-reports]
"""

import argparse
import bisect
import difflib
import json
import re
import struct
from collections import Counter, defaultdict
from pathlib import Path

from eudisc import DEFAULT_READER, REPO, Disc

# the first SDK library function in the USA executable (sceGsResetGraph): the game's code is below it
SDK_START = 0x0021FEE0
IMAGE_LOW, IMAGE_HIGH = 0x00100000, 0x01F00000
JR_RA = 0x03E00008
GP = 28
LOADS_STORES = {26, 27, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 49, 54, 55, 57, 62, 63}
LOADS = {26, 27, 30, 32, 33, 34, 35, 36, 37, 38, 39, 55}
IMMEDIATE_ALU = {8, 9, 10, 11, 12, 13, 14, 24, 25}
BRANCHES = {1, 4, 5, 6, 7, 20, 21, 22, 23}
MIN_ANCHOR = 8  # shorter functions are too common to be found by their content alone


class Elf:
    def __init__(self, data):
        self.data = data
        if data[:4] != b"\x7fELF":
            raise SystemExit("not an ELF file")
        header = struct.unpack_from("<HHIIIIIHHHHHH", data, 16)
        section_offset, entry_size, count, names_index = header[5], header[10], header[11], header[12]
        raw = [struct.unpack_from("<10I", data, section_offset + i * entry_size) for i in range(count)]
        names = raw[names_index][4]
        self.sections = {}
        for s in raw:
            name = data[names + s[0]:data.index(b"\0", names + s[0])].decode()
            self.sections[name] = {"type": s[1], "address": s[3], "offset": s[4], "size": s[5]}
        self.gp = struct.unpack_from("<I", data, self.sections[".reginfo"]["offset"] + 20)[0]
        self.text_start = self.sections[".text"]["address"]
        self.text = self.words(".text")

    def section(self, name):
        s = self.sections[name]
        return b"" if s["type"] == 8 else self.data[s["offset"]:s["offset"] + s["size"]]

    def words(self, name):
        raw = self.section(name)
        return list(struct.unpack(f"<{len(raw) // 4}I", raw[:len(raw) // 4 * 4]))

    def bytes_at(self, address, size):
        """The file's bytes at a virtual address, or None outside the sections that have them."""
        for s in self.sections.values():
            if s["type"] == 1 and s["address"] and s["address"] <= address < s["address"] + s["size"]:
                start = s["offset"] + address - s["address"]
                return self.data[start:min(start + size, s["offset"] + s["size"])]
        return None


def signed(value):
    return value - 0x10000 if value & 0x8000 else value


def normalise(words, gp):
    """The words at the "relocated" and "constants" levels, and each masked word's full address (or None)."""
    relocated, shape, referenced = [], [], [None] * len(words)
    high = {}  # register -> the high half of an address it holds
    reset_after = -1
    for i, w in enumerate(words):
        op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
        imm = w & 0xFFFF
        value = w
        if op in (2, 3):
            value = w & 0xFC000000
            referenced[i] = (w & 0x03FFFFFF) << 2
        elif op == 15:
            if 0x0010 <= imm < 0x01F0:
                value = w & 0xFFFF0000
                high[rt] = imm << 16
            else:
                high.pop(rt, None)
        elif op in LOADS_STORES or op in IMMEDIATE_ALU:
            address_use = op in LOADS_STORES or op in (9, 13, 25)
            if address_use and rs == GP:
                value = w & 0xFFFF0000
                referenced[i] = (gp + signed(imm)) & 0xFFFFFFFF
            elif address_use and rs in high:
                value = w & 0xFFFF0000
                referenced[i] = (high[rs] | imm if op == 13 else high[rs] + signed(imm)) & 0xFFFFFFFF
            if op in IMMEDIATE_ALU or op in LOADS:
                high.pop(rt, None)
        elif op == 0:
            function = w & 63
            if function in (33, 45) and (rs in high or rt in high):  # addu, daddu: an indexed address
                high[rd] = high[rs] if rs in high else high[rt]
            elif rd:
                high.pop(rd, None)
        relocated.append(value)
        if op in LOADS_STORES or op in IMMEDIATE_ALU or op in BRANCHES or op == 15:
            shape.append(value & 0xFFFF0000)
        else:
            shape.append(value)
        if w == JR_RA:
            reset_after = i + 1
        if i == reset_after:
            high.clear()
    return relocated, shape, referenced


def pack(words):
    return struct.pack(f"<{len(words)}I", *words)


def find_all(haystack, needle, low=0, high=None, limit=2):
    """Word-aligned positions (in words) of needle in haystack[low:high], at most limit of them."""
    found = []
    at = low * 4
    end = len(haystack) if high is None else high * 4
    while len(found) < limit:
        at = haystack.find(needle, at, end)
        if at < 0:
            break
        if at % 4 == 0:
            found.append(at // 4)
            at += 4
        else:
            at += 1
    return found


def usa_functions(elf):
    names = {}
    for line in (REPO / "decomp" / "config" / "symbol_addrs.txt").read_text(encoding="utf-8").splitlines():
        m = re.match(r"\s*(\S+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;.*type:func", line)
        if m:
            names.setdefault(int(m.group(2), 16), m.group(1))
    starts = set(names)
    for source in (REPO / "decomp" / "src").rglob("*.[chs]"):
        starts.update(int(a, 16) for a in re.findall(r"\bfunc_(00[0-9A-F]{6})\b",
                                                     source.read_text(encoding="utf-8", errors="replace")))
    starts.update((w & 0x03FFFFFF) << 2 for w in elf.text if w >> 26 == 3)
    end = elf.text_start + len(elf.text) * 4
    ordered = sorted(a for a in starts if elf.text_start <= a < end and a % 4 == 0)
    functions = []
    for a, b in zip(ordered, ordered[1:] + [end]):
        first, last = (a - elf.text_start) // 4, (b - elf.text_start) // 4
        while last > first and elf.text[last - 1] == 0:
            last -= 1  # alignment padding
        if last > first:
            functions.append({"address": a, "name": names.get(a, f"func_{a:08X}"), "first": first,
                              "length": last - first, "area": "game" if a < SDK_START else "sdk"})
    return functions


def increasing(pairs):
    """The longest run of (index, position) pairs, in index order, whose positions increase."""
    tails, tail_values, previous = [], [], []
    for n, (_, position) in enumerate(pairs):
        k = bisect.bisect_left(tail_values, position)
        previous.append(tails[k - 1] if k else -1)
        if k == len(tails):
            tails.append(n)
            tail_values.append(position)
        else:
            tails[k] = n
            tail_values[k] = position
    result = []
    n = tails[-1] if tails else -1
    while n >= 0:
        result.append(pairs[n])
        n = previous[n]
    return result[::-1]


def match(functions, usa_norm, pal_norm):
    usa_rel, usa_shape, _ = usa_norm
    pal_rel, pal_shape, _ = pal_norm
    pal_rel_bytes, pal_shape_bytes = pack(pal_rel), pack(pal_shape)

    def cut(stream, f):
        return stream[f["first"]:f["first"] + f["length"]]

    anchors = []
    for i, f in enumerate(functions):
        if f["length"] >= MIN_ANCHOR:
            found = find_all(pal_rel_bytes, pack(cut(usa_rel, f)))
            if len(found) == 1:
                anchors.append((i, found[0]))
    for i, position in increasing(anchors):
        functions[i]["pal"] = position

    # between the anchors, in order: the same content, then the same shape
    for level_bytes, level in ((pal_rel_bytes, usa_rel), (pal_shape_bytes, usa_shape)):
        low = 0
        for i, f in enumerate(functions):
            if "pal" in f:
                low = f["pal"] + f["length"]
                continue
            high = next((g["pal"] for g in functions[i + 1:] if "pal" in g), len(pal_rel))
            found = find_all(level_bytes, pack(cut(level, f)), low, high, limit=1)
            if found:
                f["pal"] = found[0]
                low = found[0] + f["length"]


def classify(functions, usa, pal, usa_norm, pal_norm):
    usa_rel, usa_shape, _ = usa_norm
    pal_rel, pal_shape, _ = pal_norm
    for f in functions:
        if "pal" not in f:
            continue
        a, b, n = f["first"], f["pal"], f["length"]
        if usa.text[a:a + n] == pal.text[b:b + n]:
            f["level"] = "exact"
        elif usa_rel[a:a + n] == pal_rel[b:b + n]:
            f["level"] = "relocated"
        else:
            f["level"] = "constants"
            f["constants"] = [
                {"offset": k * 4, "opcode": usa.text[a + k] >> 26, "base": (usa.text[a + k] >> 21) & 31,
                 "usa": usa_rel[a + k] & 0xFFFF, "pal": pal_rel[b + k] & 0xFFFF}
                for k in range(n) if usa_rel[a + k] != pal_rel[b + k]]

    # the rest: each run of unmatched functions against the European code between its neighbours
    i = 0
    while i < len(functions):
        if "pal" in functions[i]:
            i += 1
            continue
        j = i
        while j < len(functions) and "pal" not in functions[j]:
            j += 1
        low = functions[i - 1]["pal"] + functions[i - 1]["length"] if i else 0
        high = functions[j]["pal"] if j < len(functions) else len(pal_shape)
        run = functions[i:j]
        tokens, owner = [], []
        for k, f in enumerate(run):
            tokens += usa_shape[f["first"]:f["first"] + f["length"]]
            owner += [k] * f["length"]
        window = pal_shape[low:high]
        blocks = difflib.SequenceMatcher(None, tokens, window, autojunk=False).get_matching_blocks()
        kept = Counter()
        span = {}
        for block in blocks:
            for step in range(block.size):
                k = owner[block.a + step]
                kept[k] += 1
                at = low + block.b + step
                first, last = span.get(k, (at, at))
                span[k] = (min(first, at), max(last, at))
        for k, f in enumerate(run):
            f["level"] = "changed"
            f["similarity"] = round(kept[k] / f["length"], 3)
            if k in span:
                f["pal_span"] = [pal.text_start + span[k][0] * 4, pal.text_start + (span[k][1] + 1) * 4]
        f_total = sum(f["length"] for f in run)
        run[0]["run"] = {"functions": len(run), "usa_words": f_total, "pal_words": max(0, high - low)}
        i = j


def check_references(functions, usa, pal, usa_norm, pal_norm):
    """For matched pairs: calls that go elsewhere than the matched function, and the data address pairs."""
    to_pal = {f["address"]: pal.text_start + f["pal"] * 4 for f in functions if "pal" in f}
    calls, retargeted, data = 0, [], defaultdict(Counter)
    data_start = usa.sections[".data"]["address"]  # below it a "data address" is code or a mere constant
    for f in functions:
        if f["level"] == "changed":
            continue
        for k in range(f["length"]):
            u = usa_norm[2][f["first"] + k]
            p = pal_norm[2][f["pal"] + k]
            if u is None or p is None:
                continue
            opcode = usa.text[f["first"] + k] >> 26
            if opcode in (2, 3):
                if u in to_pal:
                    calls += 1
                    if to_pal[u] != p:
                        retargeted.append({"in": f["name"], "usa_target": u, "pal_target": p})
            elif data_start <= u < IMAGE_HIGH and u != p:  # unmoved: a constant, not an address
                data[u][p] += 1
    return calls, retargeted, data


def explain_addresses(functions, data, code_moves):
    """Marks "addresses" the "constants" functions whose differences are all moved addresses (see above)."""
    moved = Counter((pals.most_common(1)[0][0] - address) & 0xFFFF for address, pals in data.items())
    # a short distance (0x40) can as well be a coordinate that changed: those stay "constants"
    common = {d for d, n in moved.items() if n >= 8}
    common |= {d & 0xFFFF for d, n in Counter(code_moves).items() if n >= 8}  # function pointers
    common = {d for d in common if 0x400 <= d <= 0xFC00}
    for f in functions:
        if f["level"] != "constants":
            continue
        for c in f["constants"]:
            c["address"] = bool((c["opcode"] in LOADS_STORES or c["opcode"] in (9, 13, 25)) and c["base"] != 0
                                and (c["pal"] - c["usa"]) & 0xFFFF in common)
        if all(c["address"] for c in f["constants"]):
            f["level"] = "addresses"
    return sorted(common)


def uncovered(functions, pal, low_words=16):
    """The runs of European code that no USA function's match or aligned span covers."""
    covered = bytearray(len(pal.text))
    for f in functions:
        if "pal" in f:
            covered[f["pal"]:f["pal"] + f["length"]] = b"" * f["length"]
        elif "pal_span" in f:
            first, last = ((a - pal.text_start) // 4 for a in f["pal_span"])
            covered[first:last] = b"" * (last - first)
    runs, i = [], 0
    while i < len(pal.text):
        j = i
        while j < len(pal.text) and not covered[j]:
            j += 1
        if sum(1 for w in pal.text[i:j] if w) >= low_words:
            runs.append((pal.text_start + i * 4, j - i))
        i = j + 1
    return runs


def pointer_like(word):
    return IMAGE_LOW <= word < IMAGE_HIGH


def compare_data(data, usa, pal):
    """Each referenced USA address up to the next one against its European counterpart, pointers taken as equal."""
    names = {}
    for line in (REPO / "decomp" / "config" / "symbol_addrs.txt").read_text(encoding="utf-8").splitlines():
        m = re.match(r"\s*(\S+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;", line)
        if m:
            names.setdefault(int(m.group(2), 16), m.group(1))
    addresses = sorted(data)
    results = Counter()
    different = []
    ambiguous = 0
    for address, following in zip(addresses, addresses[1:] + [addresses[-1] + 4]):
        if len(data[address]) > 1:
            ambiguous += 1
        counterpart = data[address].most_common(1)[0][0]
        size = min(following - address, 0x40000)
        pool = usa.sections[".lit4"]  # the float literals, one pool: only the word that is loaded
        if pool["address"] <= address < pool["address"] + pool["size"]:
            size = 4
        a = usa.bytes_at(address, size)
        b = pal.bytes_at(counterpart, size)
        if a is None or b is None:
            results["without bytes in the file (bss)"] += 1
            continue
        size = min(len(a), len(b))
        a, b = a[:size], b[:size]
        if a == b:
            results["identical"] += 1
            continue
        words = size // 4
        wa = struct.unpack(f"<{words}I", a[:words * 4])
        wb = struct.unpack(f"<{words}I", b[:words * 4])
        wrong = sum(1 for x, y in zip(wa, wb) if x != y and not (pointer_like(x) and pointer_like(y)))
        wrong += a[words * 4:] != b[words * 4:]
        if not wrong:
            results["identical but for pointers"] += 1
        else:
            results["different"] += 1
            different.append({"usa": address, "pal": counterpart, "name": names.get(address, f"D_{address:08X}"),
                              "size": size, "words_differing": wrong})
    return results, different, ambiguous


def library_versions(elf):
    return sorted({m.decode() for m in re.findall(rb"PsIIlib[a-z0-9 ]{2,12}\d{3,4}", elf.data)})


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--usa", required=True)
    parser.add_argument("--pal", required=True)
    parser.add_argument("--reader", default=DEFAULT_READER)
    parser.add_argument("--out", default=REPO / "out" / "eu-reports")
    args = parser.parse_args()

    with Disc(args.usa, args.reader) as disc:
        usa = Elf(disc.read("\\SLUS_203.18"))
    with Disc(args.pal, args.reader) as disc:
        pal = Elf(disc.read("\\SLES_509.20"))
    functions = usa_functions(usa)
    usa_norm = normalise(usa.text, usa.gp)
    pal_norm = normalise(pal.text, pal.gp)
    match(functions, usa_norm, pal_norm)
    classify(functions, usa, pal, usa_norm, pal_norm)
    calls, retargeted, data = check_references(functions, usa, pal, usa_norm, pal_norm)
    distances = explain_addresses(functions, data, [
        pal.text_start + f["pal"] * 4 - f["address"] for f in functions if "pal" in f])
    data_results, data_different, ambiguous = compare_data(data, usa, pal)

    lines = ["# Executable comparison", "", f"gp: USA {usa.gp:#x}, PAL {pal.gp:#x}", "",
             "## Sections", "", "| section | USA size | PAL size | same bytes |", "|---|---:|---:|---|"]
    for name in [".text", ".vutext", ".data", ".vudata", ".rodata", ".lit4", ".sdata", ".sbss", ".bss"]:
        u, p = usa.sections[name], pal.sections[name]
        same = "-" if u["type"] == 8 else ("yes" if usa.section(name) == pal.section(name) else "no")
        lines.append(f"| {name} | {u['size']:#x} | {p['size']:#x} | {same} |")
    lines += ["", "## Library version strings", "", f"USA: {library_versions(usa)}",
              f"PAL: {library_versions(pal)}"]

    for area in ("game", "sdk"):
        group = [f for f in functions if f["area"] == area]
        words = sum(f["length"] for f in group)
        lines += ["", f"## Functions: {area}", "", f"{len(group)} functions, {words} instructions", "",
                  "| level | functions | % | instructions | % |", "|---|---:|---:|---:|---:|"]
        for level in ("exact", "relocated", "addresses", "constants", "changed"):
            chosen = [f for f in group if f["level"] == level]
            size = sum(f["length"] for f in chosen)
            lines.append(f"| {level} | {len(chosen)} | {100 * len(chosen) / len(group):.1f} | {size} | "
                         f"{100 * size / words:.1f} |")
        changed = [f for f in group if f["level"] == "changed"]
        lines += ["", "Changed, by the share of USA instructions kept:"]
        for low, high in ((0.9, 1.01), (0.7, 0.9), (0.4, 0.7), (0.0, 0.4)):
            lines.append(f"- {int(low * 100)}% and up (below {min(100, int(high * 100))}%): "
                         f"{sum(1 for f in changed if low <= f['similarity'] < high)}")
        lines += ["", "| function | address | instructions | kept |", "|---|---|---:|---:|"]
        lines += [f"| {f['name']} | {f['address']:#010x} | {f['length']} | {f['similarity']:.0%} |"
                  for f in changed]
        constants = [f for f in group if f["level"] == "constants"]
        lines += ["", "Other constants (offset: USA -> PAL, immediates in hex):", ""]
        for f in constants:
            real = [c for c in f["constants"] if not c["address"]]
            what = ", ".join(f"+{c['offset']:#x} {c['usa']:x}->{c['pal']:x}" for c in real[:12])
            more = f" (+{len(real) - 12})" if len(real) > 12 else ""
            lines.append(f"- {f['name']} {f['address']:#010x}: {what}{more}")

    runs = [f["run"] for f in functions if "run" in f]
    lines += ["", "## European code without a USA counterpart", "",
              f"PAL .text has {len(pal.text) - len(usa.text):+} instructions. In the unmatched runs: "
              f"USA {sum(r['usa_words'] for r in runs)} instructions, "
              f"PAL {sum(r['pal_words'] for r in runs)} words between the same neighbours.", "",
              "Runs of 16 or more instructions that nothing covers (address, words):", ""]
    lines += [f"- {a:#010x}: {n}" for a, n in uncovered(functions, pal)]
    lines += ["", "Moved distances taken as addresses (low 16 bits): " + ", ".join(f"{d:#x}" for d in distances)]

    lines += ["", "## Calls in matched functions", "",
              f"{calls} calls checked, {len(retargeted)} go elsewhere than the target's match "
              "(a changed target counts here too, as it has no match):", ""]
    lines += [f"- in {r['in']}: {r['usa_target']:#010x} -> {r['pal_target']:#010x}" for r in retargeted]

    lines += ["", "## Data referenced by matched functions", "",
              f"{len(data)} USA addresses ({ambiguous} with more than one European counterpart). Each is compared "
              "up to the next referenced one (a .lit4 float alone), so a difference may lie in an unnamed object.", ""]
    lines += [f"- {k}: {v}" for k, v in sorted(data_results.items())]
    lines += ["", "| data | USA | PAL | bytes compared | words differing |", "|---|---|---|---:|---:|"]
    lines += [f"| {d['name']} | {d['usa']:#010x} | {d['pal']:#010x} | {d['size']} | {d['words_differing']} |"
              for d in data_different]

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / "elf_compare.json").write_text(json.dumps(
        {"functions": functions, "retargeted": retargeted, "data_different": data_different}, indent=1),
        encoding="utf-8")
    (out / "elf_compare.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"report: {out / 'elf_compare.md'}")


if __name__ == "__main__":
    main()
