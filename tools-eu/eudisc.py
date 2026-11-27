"""A disc image (.iso or .chd) read through eu-discread (discread.c). Read only."""

import hashlib
import struct
import subprocess
from pathlib import Path

SECTOR = 2048
CHUNK_SECTORS = 1024
REPO = Path(__file__).resolve().parent.parent
DEFAULT_READER = REPO / "out" / "tools-eu" / "eu-discread.exe"

ARCHIVE_TOC_BYTES = 0x20000
ARCHIVE_ENTRY_BYTES = 0x40


class Disc:
    def __init__(self, image, reader=DEFAULT_READER):
        if not Path(reader).exists():
            raise SystemExit(f"{reader} is missing: build tools-eu first (tools-eu/README.md)")
        self.image = Path(image)
        self.process = subprocess.Popen([str(reader), str(image)], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        self.files = {}  # "\\DATA\\X" -> (lsn, size)
        while True:
            line = self.process.stdout.readline().decode("latin1").rstrip("\r\n")
            if line == "END":
                break
            if not line.startswith("F "):
                raise SystemExit(f"cannot read the disc image {image}")
            _, lsn, size, path = line.split(" ", 3)
            self.files[path] = (int(lsn), int(size))

    def close(self):
        self.process.stdin.close()
        self.process.wait()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def _sectors(self, lsn, count):
        self.process.stdin.write(f"{lsn} {count}\n".encode())
        self.process.stdin.flush()
        header = self._exactly(4)
        data = self._exactly(count * SECTOR)
        if struct.unpack("<I", header)[0] != count:
            raise SystemExit(f"{self.image}: sectors {lsn}+{count} could not be read (a damaged image?)")
        return data

    def _exactly(self, size):
        data = self.process.stdout.read(size)
        if len(data) != size:
            raise SystemExit(f"{self.image}: eu-discread stopped")
        return data

    def chunks(self, lsn, offset, size):
        """The bytes [offset, offset + size) from sector lsn on, in pieces."""
        sector = lsn + offset // SECTOR
        skip = offset % SECTOR
        while size > 0:
            count = min(CHUNK_SECTORS, (skip + size + SECTOR - 1) // SECTOR)
            piece = self._sectors(sector, count)[skip:skip + size]
            yield piece
            size -= len(piece)
            sector += count
            skip = 0

    def read(self, path, offset=0, size=None):
        lsn, length = self.files[path]
        if size is None:
            size = length - offset
        return b"".join(self.chunks(lsn, offset, size))

    def sha1(self, path, offset=0, size=None):
        lsn, length = self.files[path]
        if size is None:
            size = length - offset
        digest = hashlib.sha1()
        for piece in self.chunks(lsn, offset, size):
            digest.update(piece)
        return digest.hexdigest()

    def archive_members(self, path):
        """The members of a KF4 data archive: name -> (offset, size). decomp/docs/GAME_DATA.md."""
        toc = self.read(path, 0, ARCHIVE_TOC_BYTES)
        count = struct.unpack_from("<I", toc, 4)[0]
        if ARCHIVE_ENTRY_BYTES + count * ARCHIVE_ENTRY_BYTES > ARCHIVE_TOC_BYTES:
            raise SystemExit(f"{self.image}: {path}: {count} members do not fit its table")
        members = {}
        for i in range(count):
            at = ARCHIVE_ENTRY_BYTES * (i + 1)
            name = toc[at:at + 0x34].split(b"\0")[0].decode("latin1")
            size, _, offset = struct.unpack_from("<III", toc, at + 0x34)
            if name in members:
                raise SystemExit(f"{self.image}: {path}: member {name} is listed twice")
            members[name] = (offset, size)
        return members
