#!/usr/bin/env python3
"""iOS 5以降用の追加パッケージを作る。元のdylibはdpkg-divertで復元できる。"""
from pathlib import Path
import hashlib
import plistlib
import shutil
import subprocess
import sys
import tempfile
from importlib.util import spec_from_file_location, module_from_spec

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = 'com.shima.assistantxjapanese'
spec = spec_from_file_location('strings_reader', ROOT / 'tools/check-locales.py')
reader = module_from_spec(spec)
spec.loader.exec_module(reader)

def main():
    subprocess.run([sys.executable, str(ROOT / 'tools/check-locales.py')], check=True)
    stage = ROOT / 'build/package'
    stage.mkdir(parents=True, exist_ok=True)
    debian = stage / 'DEBIAN'
    debian.mkdir(exist_ok=True)
    plugin_root = 'Library/Application Support/AssistantX/Plugins'
    for name in ('Weather', 'Stocks'):
        target = stage / plugin_root / (name + '.asxplugin')
        (target / 'ja.lproj').mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / f'build/{name}.dylib', target / (name + '.dylib'))
        with (target / 'ja.lproj/Localizable.strings').open('wb') as stream:
            plistlib.dump(reader.table(ROOT / f'locales/{name}.strings'), stream, fmt=plistlib.FMT_BINARY)
    documentation = stage / 'usr/share/doc' / PACKAGE
    documentation.mkdir(parents=True, exist_ok=True)
    for document in ('LICENSE', 'THIRD_PARTY_NOTICES.md'):
        shutil.copy2(ROOT / document, documentation / document)
    (debian / 'control').write_text(f'''Package: {PACKAGE}
Name: AssistantX Japanese
Version: 0.4.0
Architecture: iphoneos-arm
Description: Japanese weather and stocks for AssistantX on iOS 5 to 7.
Maintainer: shima
Author: shima; AssistantX by Requis
Homepage: https://github.com/shima0625/AssistantX-Japanese
Section: Tweaks
Depends: com.skyglow.assistantx (>= 1.3.1), firmware (>= 5.0), firmware (<< 8.0)
''', encoding='utf-8')
    common = f'''#!/bin/sh
set -eu
package='{PACKAGE}'
base='/Library/Application Support/AssistantX/Plugins'
'''
    (debian / 'preinst').write_text(common + '''case "$1" in
  install|upgrade)
    for name in Weather Stocks; do
      path="$base/$name.asxplugin/$name.dylib"
      dpkg-divert --package "$package" --add --rename --divert "$path.assistantx-original" "$path"
    done
    ;;
esac
''', encoding='utf-8')
    (debian / 'postrm').write_text(common + '''case "$1" in
  remove|abort-install)
    for name in Weather Stocks; do
      path="$base/$name.asxplugin/$name.dylib"
      dpkg-divert --package "$package" --remove --rename --divert "$path.assistantx-original" "$path"
    done
    ;;
esac
''', encoding='utf-8')
    for name in ('preinst', 'postrm'):
        (debian / name).chmod(0o755)
        subprocess.run(['sh', '-n', str(debian / name)], check=True)
    # Scripts do not restart Siri while dpkg is replacing its files.
    (debian / 'control').chmod(0o644)
    for path in stage.rglob('*'):
        if path.is_dir(): path.chmod(0o755)
        elif path.parent != debian: path.chmod(0o644)
    output = ROOT / f'build/{PACKAGE}_0.4.0_iphoneos-arm.deb'
    # DrvFS may expose chmod(0755) as 0777. Pack from a Linux temporary directory.
    with tempfile.TemporaryDirectory(prefix='assistantx-ja-package-') as temporary:
        native = Path(temporary) / 'package'
        shutil.copytree(stage, native)
        native.chmod(0o755)
        for path in native.rglob('*'):
            path.chmod(0o755 if path.is_dir() or path.name in ('preinst', 'postrm') else 0o644)
        subprocess.run(['dpkg-deb', '--root-owner-group', '-Zgzip', '-b', str(native), str(output)], check=True)
    output.with_suffix('.deb.sha256').write_text(hashlib.sha256(output.read_bytes()).hexdigest() + '  ' + output.name + '\n', encoding='ascii')
    print(output)

if __name__ == '__main__': main()
