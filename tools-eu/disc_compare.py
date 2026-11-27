#!/usr/bin/env python3
"""Compare the USA and the European discs of King's Field IV: every file and every archive member by SHA-1.

Writes only names, sizes, hashes and counts, never the files' contents. The report names the discs' files, so
it goes to out/ (ignored by git) and is not to be committed.

    python tools-eu/disc_compare.py --usa USA.iso --pal EUROPE.chd [--out out/eu-reports]
"""

import argparse
import json
from collections import Counter, defaultdict
from pathlib import Path

from eudisc import DEFAULT_READER, REPO, Disc

USA_ARCHIVE = "\\DATA\\KF4.DAT"
LANGUAGES = ["ENG", "FRA", "GER", "ITA", "SPA"]


def pal_archive(language):
    return f"\\DATA\\KF4_{language}.DAT"


def is_filler(path):
    return path.upper().startswith("\\DUMMY")


def hash_files(disc):
    archives = {USA_ARCHIVE, *(pal_archive(l) for l in LANGUAGES)}
    result = {}
    for path, (_, size) in sorted(disc.files.items()):
        if is_filler(path) or path in archives:
            continue  # archives are compared member by member
        result[path] = {"size": size, "sha1": disc.sha1(path)}
        print(f"  {path}", flush=True)
    return result


def hash_members(disc, archive):
    lsn, _ = disc.files[archive]
    members = disc.archive_members(archive)
    result = {}
    # in disc order, so that a CHD's hunks are decompressed once
    for name, (offset, size) in sorted(members.items(), key=lambda item: item[1][0]):
        result[name] = {"size": size, "sha1": disc.sha1(archive, offset, size)}
    print(f"  {archive}: {len(result)} members", flush=True)
    return result


def kind(name):
    """A member's class for the summary: its folder and extension, with the numbers left out."""
    folder = name.rsplit("/", 1)[0] if "/" in name else "."
    extension = name.rsplit(".", 1)[-1] if "." in name else ""
    return f"{folder}/*.{extension}"


def differing(a, b):
    return sorted(n for n in set(a) & set(b) if a[n]["sha1"] != b[n]["sha1"])


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--usa", required=True)
    parser.add_argument("--pal", required=True)
    parser.add_argument("--reader", default=DEFAULT_READER)
    parser.add_argument("--out", default=REPO / "out" / "eu-reports")
    args = parser.parse_args()

    data = {}
    with Disc(args.usa, args.reader) as usa:
        print("USA")
        data["usa_files"] = hash_files(usa)
        data["usa"] = hash_members(usa, USA_ARCHIVE)
    with Disc(args.pal, args.reader) as pal:
        print("PAL")
        data["pal_files"] = hash_files(pal)
        for language in LANGUAGES:
            data[language] = hash_members(pal, pal_archive(language))

    lines = ["# Disc comparison", "", "## Files outside the archives", ""]
    by_hash = defaultdict(list)
    for side in ("usa_files", "pal_files"):
        for path, info in data[side].items():
            by_hash[info["sha1"]].append(f"{side[:3]}:{path}")
    lines.append("Identical contents (every group of two or more):")
    lines += [f"- {' = '.join(group)}" for group in by_hash.values() if len(group) > 1]
    same_name = set(data["usa_files"]) & set(data["pal_files"])
    lines += ["", "Same path, different contents:"]
    lines += [f"- {p}" for p in sorted(same_name)
              if data["usa_files"][p]["sha1"] != data["pal_files"][p]["sha1"]]

    lines += ["", "## Archive members", "", "| pair | common | only left | only right | differ |",
              "|---|---:|---:|---:|---:|"]
    pairs = [("usa", "ENG")] + [("ENG", l) for l in LANGUAGES[1:]]
    for left, right in pairs:
        a, b = data[left], data[right]
        lines.append(f"| {left} / {right} | {len(set(a) & set(b))} | {len(set(a) - set(b))} | "
                     f"{len(set(b) - set(a))} | {len(differing(a, b))} |")
    for left, right in pairs:
        names = differing(data[left], data[right])
        lines += ["", f"### {left} / {right} by class", "", "| class | differ | of | same size |", "|---|---:|---:|---:|"]
        total = Counter(kind(n) for n in data[left])
        same_size = Counter(kind(n) for n in names if data[left][n]["size"] == data[right][n]["size"])
        for k, count in sorted(Counter(kind(n) for n in names).items()):
            lines.append(f"| {k} | {count} | {total[k]} | {same_size[k]} |")
        lines += ["", "Members: " + ", ".join(names)]

    everywhere = set(data["usa"])
    for language in LANGUAGES:
        everywhere &= {n for n in data["usa"] if n in data[language]
                       and data[language][n]["sha1"] == data["usa"][n]["sha1"]}
    localised = sorted({n for l in LANGUAGES[1:] for n in differing(data["ENG"], data[l])})
    lines += ["", "## Summary", "",
              f"- members identical in the USA archive and all five PAL archives: {len(everywhere)}",
              f"- members that differ between PAL languages: {len(localised)}",
              f"- of those, also different between USA and PAL English: "
              f"{len(set(localised) & set(differing(data['usa'], data['ENG'])))}"]

    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    (out / "disc_compare.json").write_text(json.dumps(data, indent=1), encoding="utf-8")
    (out / "disc_compare.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"report: {out / 'disc_compare.md'}")


if __name__ == "__main__":
    main()
