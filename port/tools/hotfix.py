"""Build optional cumulative hotfixes alongside the unchanged full ZIPs."""
import hashlib
import json
import os
import re
import subprocess
from pathlib import Path
from zipfile import ZipFile
import update_key

PLATFORMS = ('windows-x64', 'linux-x64', 'macos-arm64')


def version(tag):
    if tag == 'v01.41.0':
        return (0,1,41,0,0,0)
    alias = re.fullmatch(r'v1\.41\.0-R1\.(\d{1,9})',tag)
    if alias:
        return (1,0,int(alias[1]),0,0,0)
    plain = re.fullmatch(r'v(\d{1,9})\.(\d{1,9})\.(\d{1,9})',tag)
    if plain:
        return tuple(map(int,plain.groups()))+(0,0,0)
    m = re.fullmatch(r'v(\d{1,9})\.(\d{1,9})\.(\d{1,9})\.(\d{1,9})-R(\d{1,9})(?:\.(\d{1,9}))?', tag)
    if not m:
        raise ValueError('Expected a canonical BT4 release tag')
    return tuple(map(int, m.groups('0')))


def gh(path):
    return subprocess.check_output(['gh', 'api', '-H', 'Accept: application/octet-stream', path])


def latest_base(repo, target):
    latest = json.loads(subprocess.check_output(['gh', 'api', repo + '/releases/latest']))
    tag = latest['tag_name']
    if version(tag) >= version(target):
        raise ValueError('Hotfix must advance Latest')
    name = 'BT4decomp-windows-x64.zip'
    assets = {a['name']: a['id'] for a in latest['assets']}
    if not any(k.endswith(('.plan', '.plan.sig')) for k in assets):
        return tag
    def read(suffix):
        return gh(repo + '/releases/assets/' + str(assets[name + suffix]))
    data = read('.plan')
    if not update_key.verify(update_key.header_key(), data, bytes.fromhex(read('.plan.sig').decode())):
        raise ValueError('Untrusted previous plan')
    magic, base, previous, platform, digest = data.decode().splitlines()[0].split()
    if (magic, previous, platform) != ('BT4-HF1', tag, name) or version(base) >= version(tag):
        raise ValueError('Wrong previous plan')
    return base


def sha(stream):
    h = hashlib.sha256()
    for block in iter(lambda: stream.read(1048576), b''):
        h.update(block)
    return h.hexdigest()


def baseline(repo, tag, name):
    """Index only a signature-verified full archive for the stated release."""
    import io
    release = json.loads(subprocess.check_output(['gh', 'api', repo + '/releases/tags/' + tag]))
    if release['tag_name'] != tag or release['draft'] or release['prerelease']:
        raise ValueError('Unexpected baseline')
    assets = {a['name']: a['id'] for a in release['assets']}
    def fetch(n):
        return gh(repo + '/releases/assets/' + str(assets[n]))
    signature = bytes.fromhex(fetch(name + '.sig').decode())
    archive = fetch(name)
    if not update_key.verify(update_key.header_key(), archive, signature):
        raise ValueError('Invalid baseline signature')
    with ZipFile(io.BytesIO(archive)) as src:
        result = {}
        for item in src.infolist():
            if not item.is_dir():
                with src.open(item) as stream:
                    result[item.filename] = sha(stream)
        return result


def build(full, base, target, previous=None):
    if version(base) >= version(target):
        raise ValueError('Wrong base')
    small = full.with_name(full.name + '.hotfix.zip')
    plan = full.with_name(full.name + '.plan')
    required = []
    seen = set()
    exe = 'BT4decomp.exe' if 'windows' in full.name else 'BT4decomp'
    with ZipFile(full) as src, ZipFile(small, 'w') as out:
        for item in src.infolist():
            if item.is_dir():
                continue
            path = item.filename
            rel = path.removeprefix('BT4decomp/')
            if (rel == path or rel.lower() in seen or any(c in rel for c in '\r\n\\:\x00')
                    or any(p in ('', '.', '..') for p in rel.split('/')) or len(rel.encode()) > 510):
                raise ValueError(path)
            seen.add(rel.lower())
            # Keep the runtime together. Never require a locally customized file.
            managed = (rel.startswith(('modern_renders/', 'tbo/', 'lib/', 'licenses/', 'fonts/'))
                       or rel in ('SDL3.dll', 'libdatachannel.dll', 'libopus-0.dll', 'libwinpthread-1.dll'))
            if managed and rel != 'fonts/fonts.tsv':
                with src.open(item) as f:
                    digest = sha(f)
                if previous is None or previous.get(path) == digest:
                    required.append(digest + ' ' + rel)
                    continue
            out.writestr(item, src.read(item))
    if not {exe.lower(), exe.lower()+'.mem', 'bt4decomp.dat', 'bt4_version.txt'} <= seen:
        raise ValueError('Missing runtime')
    if not all(any(path.startswith(prefix) for path in seen) for prefix in ('modern_renders/', 'tbo/')):
        raise ValueError('Missing full resources')
    with small.open('rb') as f:
        header = f'BT4-HF1 {base} {target} {full.name} {sha(f)}'
    data = ('\n'.join([header, *sorted(required)]) + '\n').encode()
    if (not required or len(data) > 1048576 or
            small.stat().st_size + len(data) + 258 >= full.stat().st_size):
        small.unlink()
        plan.unlink(missing_ok=True)
        return False
    plan.write_bytes(data)
    print(header, len(required), 'verified base files required')
    return True


if __name__ == '__main__':
    target = os.environ['GITHUB_REF_NAME']
    base = latest_base('repos/' + os.environ['GITHUB_REPOSITORY'], target)
    for platform in PLATFORMS:
        full = Path('release-assets') / f'BT4decomp-{platform}.zip'
        previous = baseline('repos/' + os.environ['GITHUB_REPOSITORY'], base, full.name)
        if not build(full, base, target, previous):
            # All platforms follow one release policy. Keep the full ZIPs intact.
            for suffix in ('.plan', '.hotfix.zip'):
                for item in full.parent.glob('BT4decomp-*.zip' + suffix):
                    item.unlink()
            print('No useful partial package. Shipping complete archives only.')
            break
