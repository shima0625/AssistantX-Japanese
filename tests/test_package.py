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

def check_slice(data, label):
    magic, cpu, subtype, kind, count = struct.unpack_from('<5I', data)
    expected = {(0xfeedface, 12, 9): 0x50000, (0xfeedfacf, 0x0100000c, 0): 0x70000}
    key = (magic, cpu, subtype & 0xff)
    assert key in expected and kind == 6, label
    position = 32 if magic == 0xfeedfacf else 28
    minimum, signed = None, False
    for _ in range(count):
        cmd, size = struct.unpack_from('<2I', data, position)
        assert size >= 8 and position + size <= len(data)
        if cmd == 0x25: minimum = struct.unpack_from('<I', data, position + 8)[0]
        if cmd == 0x1d: signed = True
        assert cmd != 0x24, 'macOS向けの成果物'
        position += size
    assert minimum == expected[key] and signed, label
    return cpu

def check_macho(path):
    data = path.read_bytes()
    assert struct.unpack_from('>I', data)[0] == 0xcafebabe, path
    count = struct.unpack_from('>I', data, 4)[0]
    cpus = []
    for index in range(count):
        _, _, offset, size, _ = struct.unpack_from('>5I', data, 8 + 20 * index)
        cpus.append(check_slice(data[offset:offset + size], f'{path} #{index}'))
    assert sorted(cpus) == [12, 0x0100000c], path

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
        # An AssistantX update installs its new plugins at the diverted path.
        for relative in FILES:
            path = subprocess.run([str(wrapper), '--truename', '/' + relative], env=env, check=True,
                                  stdout=subprocess.PIPE, text=True).stdout.strip()
            assert path == '/' + relative + '.assistantx-original', path
            (root / path.lstrip('/')).write_bytes(b'updated-plugin')
        script('postrm', 'remove')
        for relative in FILES:
            assert (root / relative).read_bytes() == b'updated-plugin'
            (root / relative).write_bytes(b'original-plugin')
            assert not (root / (relative + '.assistantx-original')).exists()
        script('preinst', 'install')
        script('postrm', 'abort-install')
        for relative in FILES: assert (root / relative).read_bytes() == b'original-plugin'

for relative in FILES: check_macho(STAGE / relative)
lifecycle()
print('配布物: armv7(iOS 5.0)・arm64(iOS 7.0)・署名、追加・更新・本体の更新・削除・導入中断時の復元を確認しました。')
