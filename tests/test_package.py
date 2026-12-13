#!/usr/bin/env python3
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'build/package'
BASE = 'Library/Application Support/AssistantX/Plugins'
FILES = [f'{BASE}/{name}.asxplugin/{name}.dylib' for name in ('Weather', 'Stocks')]

def check_macho(path):
    data = path.read_bytes()
    magic, cpu, subtype, kind, count, _, _ = struct.unpack_from('<7I', data)
    assert (magic, cpu, subtype, kind) == (0xfeedface, 12, 9, 6), path
    position, minimum, signed = 28, None, False
    for _ in range(count):
        cmd, size = struct.unpack_from('<2I', data, position)
        assert size >= 8 and position + size <= len(data)
        if cmd == 0x25: minimum = struct.unpack_from('<I', data, position + 8)[0]
        if cmd == 0x1d: signed = True
        assert cmd != 0x24, 'macOS向けの成果物'
        position += size
    assert minimum == 0x50000 and signed, path

def lifecycle():
    with tempfile.TemporaryDirectory(prefix='package-test-', dir=ROOT / 'build') as folder:
        root = Path(folder)
        bindir = root / 'bin'
        bindir.mkdir()
        wrapper = bindir / 'dpkg-divert'
        wrapper.write_text('#!/bin/sh\nexec /usr/bin/dpkg-divert --root "$AX_TEST_ROOT" "$@"\n')
        wrapper.chmod(0o755)
        (root / 'var/lib/dpkg').mkdir(parents=True)
        env = dict(os.environ, AX_TEST_ROOT=str(root), PATH=str(bindir) + ':' + os.environ['PATH'])
        def script(name, action):
            subprocess.run(['sh', str(STAGE / 'DEBIAN' / name), action], env=env, check=True, stdout=subprocess.PIPE)
        for relative in FILES:
            target = root / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(b'original-plugin')
        script('preinst', 'install')
        for relative in FILES:
            assert (root / (relative + '.assistantx-original')).read_bytes() == b'original-plugin'
            shutil.copyfile(STAGE / relative, root / relative)
        script('preinst', 'upgrade')
        for relative in FILES:
            assert (root / (relative + '.assistantx-original')).read_bytes() == b'original-plugin'
            (root / relative).unlink()
        script('postrm', 'remove')
        for relative in FILES:
            assert (root / relative).read_bytes() == b'original-plugin'
            assert not (root / (relative + '.assistantx-original')).exists()
        script('preinst', 'install')
        script('postrm', 'abort-install')
        for relative in FILES: assert (root / relative).read_bytes() == b'original-plugin'

for relative in FILES: check_macho(STAGE / relative)
lifecycle()
print('配布物: armv7・iOS 5.0・署名、追加・更新・削除・導入中断時の復元を確認しました。')
