"""Pack the BT4 archives and original BT3 models into one indexed asset bank."""
import argparse
from hashlib import sha256
from pathlib import Path
import os
import tempfile
import re
import struct
import zlib
from zipfile import ZIP_DEFLATED, ZIP_STORED, ZipFile, ZipInfo

GROUPS = ("pzs4us0", "pzs4us1", "pzs4us2", "pzs4us3", "pzs3us1")
HEADER = struct.Struct("<8sII")
ENTRY = struct.Struct("<IIQII")
MAX_FILE_SIZE = 64 * 1024 * 1024


def write_bank(out, bt4_data, bt3_data, progress=None):
    files = []
    for group, name in enumerate(GROUPS):
        folder = (bt3_data if group == 4 else bt4_data) / name
        items = []
        for path in folder.iterdir():
            if not path.is_file() or not re.fullmatch(r"[0-9]{1,6}[.]bin", path.name):
                raise ValueError(f"Invalid archive entry: {path}")
            items.append((group << 24 | int(path.stem), path))
        if not items:
            raise ValueError(f"Empty archive folder: {folder}")
        files.extend(sorted(items))
    if len({key for key, _ in files}) != len(files):
        raise ValueError("Duplicate archive entry number")

    out.write(HEADER.pack(b"BT4BANK1", len(files), 0))
    offset = HEADER.size
    unique = {}
    index = bytearray()
    previous_group = 0
    for key, path in files:
        group = key >> 24
        if progress and group != previous_group:
            progress(GROUPS[previous_group], offset)
        previous_group = group
        if path.stat().st_size > MAX_FILE_SIZE:
            raise ValueError(f"Archive entry exceeds the runtime limit: {path}")
        data = path.read_bytes()
        digest = sha256(data).digest()
        record = unique.get(digest)
        if record is None:
            compressed = zlib.compress(data, 7)
            stored = compressed if len(compressed) < len(data) else data
            record = len(data), offset, len(stored), zlib.crc32(data)
            unique[digest] = record
            out.write(stored)
            offset += len(stored)
        index.extend(ENTRY.pack(key, *record))
    out.write(index)
    if progress:
        progress(GROUPS[previous_group], offset)
    return len(files), len(unique), offset + len(index)



def write_portable(archive, runtime, bt4_data, bt3_data, progress=None):
    for name in ("BT4decomp.exe", "BT4decomp.dat", "SDL3.dll"):
        if not (runtime / name).is_file():
            raise ValueError(f"Missing packaged Windows runtime file: {name}")
    for path in sorted(runtime.rglob("*")):
        relative = path.relative_to(runtime)
        if relative.parts[0] in ("gamedata", "bt3-assets", "saves") or relative.name == "settings.ini":
            continue
        if path.is_file():
            archive.write(path, relative.as_posix())
    for name in (".bt4-language", ".installed-bt4-b14rev2"):
        archive.write(bt4_data / name, f"gamedata/{name}")
    for folder in ("disc", "game-text"):
        for path in sorted((bt4_data / folder).rglob("*")):
            if path.is_file():
                archive.write(path, "gamedata/" + path.relative_to(bt4_data).as_posix())
    member = ZipInfo("gamedata/assets.b4p")
    member.compress_type = ZIP_STORED
    with archive.open(member, "w", force_zip64=True) as out:
        return write_bank(out, bt4_data, bt3_data, progress)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bt4_data", type=Path)
    parser.add_argument("bt3_data", type=Path)
    parser.add_argument("target", type=Path)
    parser.add_argument("--runtime", type=Path, help="create a portable ZIP from this packaged Windows runtime")
    args = parser.parse_args()
    if args.target.exists():
        parser.error(f"target already exists: {args.target}")
    with tempfile.NamedTemporaryFile(dir=args.target.parent, prefix=args.target.name + ".", suffix=".partial", delete=False) as stream:
        partial = Path(stream.name)
    try:
        if args.runtime:
            with ZipFile(partial, "w", ZIP_DEFLATED, compresslevel=6) as archive:
                result = write_portable(archive, args.runtime, args.bt4_data, args.bt3_data)
            with ZipFile(partial) as archive:
                damaged = archive.testzip()
                if damaged:
                    raise ValueError(f"ZIP verification failed: {damaged}")
        else:
            with partial.open("wb") as out:
                result = write_bank(out, args.bt4_data, args.bt3_data)
        os.link(partial, args.target)
    finally:
        partial.unlink()
    print(f"{result[0]} entries, {result[1]} distinct inputs, {result[2]} bytes")


if __name__ == "__main__":
    main()
