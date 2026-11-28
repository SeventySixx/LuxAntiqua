#!/usr/bin/env python3
"""The European disc's opening and ending movies, for the work on their subtitles: each movie's sound as a WAV
file, and the SHA-1 of its pictures alone, which says whether two languages' movies differ in their sound only.

What it writes is the game's own: it goes to out/ (ignored by git) and is never to be committed.

    python tools-eu/movie_audio.py --pal EUROPE.chd [--out out/eu-movies] [--languages E I] [--pictures]
"""

import argparse
import hashlib
import struct
import subprocess
import wave
from pathlib import Path

from eudisc import DEFAULT_READER, REPO, Disc

MOVIES = ["KF4OP", "KF4ED"]
LETTERS = ["E", "F", "G", "I", "S"]


def pcm_of(data):
    """A PSS movie's sound as 48 kHz stereo samples, from its private stream (port/sdk/libmpeg.c, port_mpeg_load_pcm):
    an "SShd" header, then the "SSbd" body, blocks of 512 bytes a channel in turn."""
    body = bytearray()
    at = 0
    while at + 6 <= len(data):
        if data[at:at + 3] != b"\0\0\1" or data[at + 3] == 0xB9:
            break
        stream = data[at + 3]
        if stream == 0xBA:
            at += 14 + (data[at + 13] & 7)
            continue
        size = 6 + (data[at + 4] << 8 | data[at + 5])
        if stream == 0xBD:
            payload = 9 + data[at + 8]
            if data[at + payload:at + payload + 4] == b"\xff\xa0\0\0":
                body += data[at + payload + 4:at + size]
        at += size
    if body[:4] != b"SShd" or body[32:36] != b"SSbd":
        raise SystemExit("the movie's sound is not in the known format")
    header = struct.unpack_from("<5I", body, 4)
    if header != (24, 1, 48000, 2, 512):
        raise SystemExit(f"the movie's sound has an unknown layout: {header}")
    size = struct.unpack_from("<I", body, 36)[0]
    blocks = body[40:40 + size]
    if len(blocks) != size or size % 1024:
        raise SystemExit("the movie's sound is cut short")
    stereo = bytearray(size)
    for block in range(0, size, 1024):
        for channel in range(2):
            samples = blocks[block + 512 * channel:block + 512 * channel + 512]
            stereo[block + 2 * channel:block + 1024:4] = samples[0::2]
            stereo[block + 2 * channel + 1:block + 1024:4] = samples[1::2]
    return bytes(stereo)


def pictures_sha1(movie):
    """The SHA-1 of the video stream's bytes, as ffmpeg takes it out of the movie"""
    process = subprocess.Popen(["ffmpeg", "-v", "error", "-i", str(movie), "-map", "0:v:0", "-c", "copy", "-f",
                                "mpeg2video", "-"], stdout=subprocess.PIPE)
    digest = hashlib.sha1()
    length = 0
    for piece in iter(lambda: process.stdout.read(1 << 20), b""):
        digest.update(piece)
        length += len(piece)
    if process.wait() or not length:
        raise SystemExit(f"ffmpeg could not read the pictures of {movie}")
    return digest.hexdigest(), length


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--pal", required=True, help="the European disc image")
    parser.add_argument("--out", type=Path, default=REPO / "out" / "eu-movies")
    parser.add_argument("--reader", type=Path, default=DEFAULT_READER)
    parser.add_argument("--languages", nargs="+", default=LETTERS, choices=LETTERS)
    parser.add_argument("--pictures", action="store_true", help="compare the video streams too (needs ffmpeg)")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    with Disc(args.pal, args.reader) as disc:
        for movie in MOVIES:
            for letter in args.languages:
                name = f"{movie}_{letter}"
                data = disc.read(f"\\DATA\\{name}.PSS")
                sound = pcm_of(data)
                with wave.open(str(args.out / f"{name}.wav"), "wb") as out:
                    out.setnchannels(2)
                    out.setsampwidth(2)
                    out.setframerate(48000)
                    out.writeframes(sound)
                line = f"{name}: sound {len(sound) / 192000:.2f} s, SHA-1 {hashlib.sha1(sound).hexdigest()[:12]}"
                if args.pictures:
                    copy = args.out / f"{name}.PSS"
                    copy.write_bytes(data)
                    digest, length = pictures_sha1(copy)
                    line += f"; pictures {length} bytes, SHA-1 {digest[:12]}"
                print(line, flush=True)


if __name__ == "__main__":
    main()
