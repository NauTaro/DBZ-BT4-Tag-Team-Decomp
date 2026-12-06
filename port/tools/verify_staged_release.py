"""Verify the bulk inputs to a signed release without downloading the base data."""
import json
from pathlib import Path
import re
import sys

from bundle_bt3_bank import EXPECTED_SHA256


def verify(release):
    if not release.get('draft') or release.get('tag_name') not in ('bt4-release-staging', 'v0.1.40.0'):
        raise ValueError('Expected an unpublished staging draft for the new release')
    compact = Path(__file__).resolve().parents[1] / 'setup' / 'compact_install.inc'
    pieces = re.findall(r'\{"(BT4decomp-GameData\.zip\.00[12])", (\d+)ull, "([a-f0-9]{64})"\}', compact.read_text())
    if len(pieces) != 2:
        raise ValueError('Expected two game data assets')
    required = {name: (int(size), digest) for name, size, digest in pieces}
    bank_name = 'BT4decomp-bt3-bank.b4p'
    required[bank_name] = (258692898, EXPECTED_SHA256)
    assets = {asset['name']: asset for asset in release['assets']}
    for name, (size, digest) in required.items():
        asset = assets.get(name, {})
        if asset.get('size') != size or asset.get('digest') != f'sha256:{digest}' or asset.get('state') != 'uploaded':
            raise ValueError(f'Missing or invalid staging asset: {name}')
    return int(assets[bank_name]['id'])


if __name__ == '__main__':
    print(verify(json.loads(Path(sys.argv[1]).read_text(encoding='utf-8'))))
