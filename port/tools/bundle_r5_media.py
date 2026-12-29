"""Add the checked R5 shared assets to each platform before signing."""
import hashlib, os, shutil, sys, tempfile
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from copy import copy

DIGEST = "0852b31a5a74b5155bf1579b71b5ace74244cb3d852ca3fbea1f1912f9600785"
CAMERA = "3739808e7a68b37e2a738804b6b46167f17b346b977b08dc58b4b449539f3f68"
ROOT = "BT4decomp/"
MOD = ROOT + "mods/modern_camera/mod.lua"

def sha(stream):
    h = hashlib.sha256()
    for b in iter(lambda: stream.read(1048576), b""):
        h.update(b)
    return h.hexdigest()

def check(condition, message):
    if not condition:
        raise ValueError(message)

def package_name(platform_zip, name, digest):
    if platform_zip.name == "BT4decomp-windows-x64.zip" and name == ROOT + "modern_renders/Modern.zip":
        rel = f"modern_renders/Modern-{digest[:16]}.zip"
        loader = Path(__file__).resolve().parents[1] / "src/gs/gs_texpack.c"
        check(f'add_zip("{rel}");' in loader.read_text(), "Update the Windows pack name in gs_texpack.c")
        cleanup = loader.with_name("modern_cleanup.h").read_text()
        check(f'#define BT4_MODERN_SHA "{digest}"' in cleanup and
              f'#define BT4_MODERN_NAME "{Path(rel).name}"' in cleanup,
              "Pack digest and cleanup target must match shipped media")
        return ROOT + rel
    return name

def merge(path, media, hashes):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as tmp:
        out = Path(tmp.name)
    try:
        with ZipFile(path) as src, ZipFile(out, "w", ZIP_DEFLATED, compresslevel=2) as dest:
            paths = set()
            expected = {package_name(path, key, value): value for key, value in hashes.items()}
            check(len(expected) == len(hashes), "duplicate media destination")
            for item in src.infolist():
                n = item.filename
                key = n.lower().replace(chr(92), "/")
                check(n.startswith(ROOT) and ".." not in key.split("/") and "exclusive-costumes/" not in key and key not in paths, n)
                paths.add(key)
                if n in hashes or n in expected:
                    continue
                with src.open(item) as f, dest.open(copy(item), "w") as w:
                    shutil.copyfileobj(f, w, 1048576)
            check(MOD.lower() in paths, "missing camera")
            for n in hashes:
                target = package_name(path, n, hashes[n])
                check(target.lower() not in paths or target in src.namelist(), "case conflict")
                paths.add(target.lower())
                with media.open(n[len(ROOT):]) as f, dest.open(target, "w") as w:
                    shutil.copyfileobj(f, w, 1048576)
        expected[MOD] = CAMERA
        with ZipFile(out) as z:
            for n, digest in expected.items():
                with z.open(n) as f:
                    check(sha(f) == digest, n)
            if path.name == "BT4decomp-windows-x64.zip":
                check(not any(n.lower() == "bt4decomp/modern_renders/modern.zip" for n in z.namelist()),
                      "legacy Windows archive must not be a swap target")
            check(z.testzip() is None, "CRC failure")
        os.replace(out, path)
        print(path, len(expected), "shared files verified")
    finally:
        out.unlink(missing_ok=True)

def run(file, archives):
    with open(file, "rb") as f:
        check(sha(f) == DIGEST, "incorrect media ZIP")
    with ZipFile(file) as media:
        hashes = {}
        for n in media.namelist():
            check(n.startswith(("modern_renders/", "tbo/audio/jiren/", "tbo/opening/")) and ".." not in n.split("/"), n)
            with media.open(n) as f:
                hashes[ROOT+n] = sha(f)
        check(len(hashes) == len(media.namelist()) == 238, "incomplete media")
        for path in archives:
            run_path = Path(path)
            merge(run_path, media, hashes)

if __name__ == "__main__":
    if len(sys.argv) < 3:
        raise SystemExit("Usage: bundle_r5_media.py MEDIA.zip PLATFORM.zip [...]")
    run(sys.argv[1], sys.argv[2:])
