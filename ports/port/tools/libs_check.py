#!/usr/bin/env python
# usage: python -I port/tools/libs_check.py   (needs gh, signed in)
# The libraries the ports carry or link, each against its project's latest release, with the project's own published
# security advisories. Run it before each release. BEHIND isn't always worth taking: read what changed first.
import json, re, subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def read(path, pattern):
    m = re.search(pattern, (ROOT / path).read_text(encoding='utf8'), re.M)
    return '.'.join(m.groups()) if m else '?'


def gh(path):
    r = subprocess.run(['gh', 'api', path], capture_output=True, text=True, encoding='utf8')
    return json.loads(r.stdout) if r.returncode == 0 else None


def digits(v):
    return [int(x) for x in re.findall(r'\d+', v)]


CHDR = 'port/ext/libchdr/'
FLAC = CHDR + 'include/dr_libs/dr_flac.h'
LIBS = [    # name, repo, ours, seen by: the network or a file of the player's own
    ('GekkoNet', 'HeatXD/GekkoNet', read('port/ext/gekkonet/VERSION.txt', r'tag (v\d+-[0-9a-f]+)'), 'network'),
    ('Monocypher', 'LoupVaillant/Monocypher', read('NOTICE.md', r'monocypher\.org\) ([\d.]+)'), 'network'),
    ('SDL', 'libsdl-org/SDL', read('tools/linux/Dockerfile', r'release-(\d+\.\d+\.\d+)'), 'pads, window'),
    ('zstd', 'facebook/zstd', read(CHDR + 'deps/zstd-1.5.7/zstd.h', r'VERSION_MAJOR +(\d+)[\s\S]*?VERSION_MINOR +(\d+)[\s\S]*?VERSION_RELEASE +(\d+)'), 'CHD'),
    ('miniz', 'richgel999/miniz', next((ROOT / CHDR / 'deps').glob('miniz-*')).name[6:], 'CHD'),
    ('dr_flac', 'mackron/dr_libs', read(FLAC, r'VERSION_MAJOR +(\d+)[\s\S]*?VERSION_MINOR +(\d+)[\s\S]*?VERSION_REVISION +(\d+)'), 'CHD'),
]
for name, repo, ours, seen in LIBS:
    latest = gh(f'repos/{repo}/releases/latest')
    tag, date = (latest['tag_name'], latest['published_at'][:10]) if latest else ('no releases', '')
    if not latest:
        state = 'look by hand'
    elif name == 'GekkoNet':
        state = 'current' if tag == ours else 'BEHIND'
    else:
        state = 'current' if digits(ours) >= digits(tag) else 'BEHIND'
    print(f'{name:11} {ours:26} latest {tag:26} {date:10}  {state:12} ({seen})')
    for a in gh(f'repos/{repo}/security-advisories') or []:
        print(f"    {a['ghsa_id']} {a['severity']} {(a['published_at'] or '')[:10]} {a['summary']}")
