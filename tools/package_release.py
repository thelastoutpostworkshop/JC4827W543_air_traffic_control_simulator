"""Package a local Arduino Maker Workshop build. Never opens a serial port."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
from struct import unpack_from
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
PROFILE = 'atc-jc4827w543'
SKETCH = 'JC4827W543_air_traffic_control_simulator'
INO = SKETCH + '.ino'
GUIDES = ('INSTALL.md', 'CHANGELOG.md', 'LICENSE', 'THIRD_PARTY.md')
VERSIONS = ('esp32:esp32 (3.3.12)', 'GFX Library for Arduino (1.7.0)', 'TAMC_GT911 (1.0.2)')


def require(ok, message):
    if not ok:
        raise ValueError(message)


def release_settings(yaml):
    # Only inspect the named block in Maker Workshop's plain sketch.yaml format.
    lines = yaml.splitlines()
    header = f'  {PROFILE}:'
    require(lines.count(header) == 1, 'Missing or duplicate release profile')
    settings = []
    for line in lines[lines.index(header) + 1:]:
        if line.strip() and not line.startswith('    '):
            break
        settings.append(line.strip())
    return settings


def source_files():
    names = [INO, 'README.md', 'PLAN.md', 'sketch.yaml', 'extras/PortAlder-HD.zip', *GUIDES]
    for pattern in ('src/**/*', 'tests/**/*', 'assets/*.txt', 'docs/*.png', 'tools/*.py'):
        for path in ROOT.glob(pattern):
            if path.is_file() and path.suffix in ('.cpp', '.h', '.S', '.txt', '.png', '.py'):
                names.append(path.relative_to(ROOT).as_posix())
    data = {name: (ROOT / name).read_bytes() for name in names}
    # Drop only local serial settings. Preserve the board configuration.
    profile = data['sketch.yaml'].decode()
    profile = re.sub(r'^    port(?:_config)?:[^\n]*\n(?:      [^\n]*\n)*', '', profile, flags=re.M)
    release = '\n'.join(release_settings(profile))
    require(all(v in release for v in VERSIONS), 'Unexpected release dependencies')
    data['sketch.yaml'] = profile.encode()
    return data


def check_build(build, sources):
    options = json.loads((build / 'build.options.json').read_text(encoding='utf-8'))
    board = options['fqbn']
    require('fqbn: ' + board in release_settings(sources['sketch.yaml'].decode()),
            'Build and release profile differ')
    require(board.startswith('esp32:esp32:esp32s3:') and
            {'FlashSize=4M', 'PartitionScheme=huge_app', 'PSRAM=opi', 'EraseFlash=none'}
            <= set(board.split(':')[-1].split(',')), 'Unexpected board or partition layout')
    for name, contents in sources.items():
        if name != INO and not name.startswith('src/'):
            continue
        # Arduino inserts source locations and prototypes in its sketch copy.
        path = build / 'sketch' / (name + '.cpp' if name == INO else name)
        lines = path.read_bytes().splitlines()
        filtered = [line for line in lines if not line.startswith(b'#line ') and not
                    (name == INO and line in (b'void setup();', b'void loop();'))]
        if name == INO and filtered and filtered[-1] == b'':
            filtered.pop()  # The sketch preprocessor adds a final blank line.
        require(filtered == contents.splitlines(), 'Recompile changed file ' + name)


def firmware(build, version):
    images = [
        (0, 0x8000, 'bootloader.bin', INO + '.bootloader.bin'),
        (0x8000, 0x9000, 'partitions.bin', INO + '.partitions.bin'),
        (0xe000, 0x10000, 'boot_app0.bin', 'boot_app0.bin'),
        (0x10000, 0x310000, 'Tower-Control.bin', INO + '.bin'),
    ]
    # Reconstruct the complete flash layout only in memory. Distribute split files
    # to leave the player's NVS region untouched on a normal upgrade.
    flash = bytearray(b'\xff' * 0x400000)
    data = {}
    for offset, end, name, source in images:
        blob = (build / source).read_bytes()
        require(0 < len(blob) <= end - offset, 'Invalid image size for ' + name)
        flash[offset:offset + len(blob)] = blob
        data[name] = blob
    require(flash == (build / (INO + '.merged.bin')).read_bytes(), 'Mismatched build artifacts')
    # The developer profile shares the release name up to the "-dev" suffix.
    marker = ('Tower Control / ' + version + ' / ' + PROFILE).encode() + b'\0'
    require(marker in data['Tower-Control.bin'], 'Expected the release profile and current source version')
    parts = {}
    for offset in range(0x8000, 0x9000, 32):
        magic, kind, sub, start, size, label = unpack_from('<HBBII16s', flash, offset)
        if magic != 0x50aa:
            break
        parts[label.rstrip(b'\0')] = (kind, sub, start, size)
    require(parts.get(b'nvs') == (1, 2, 0x9000, 0x5000) and
            parts.get(b'otadata') == (1, 0, 0xe000, 0x2000) and
            parts.get(b'app0') == (0, 16, 0x10000, 0x300000), 'Unexpected binary partition table')
    return data


def checksums(data):
    return ''.join(f'{sha256(blob).hexdigest()}  {name}\n' for name, blob in sorted(data.items())).encode()


def archive(path, folder, data):
    with ZipFile(path, 'w') as output:
        for name, contents in sorted(data.items()):
            entry = ZipInfo(folder + '/' + name)
            entry.external_attr = 0o100644 << 16
            output.writestr(entry, contents, compress_type=ZIP_DEFLATED)
    with ZipFile(path) as packed:
        require(packed.testzip() is None, 'Bad ZIP ' + path.name)
    print(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, default=ROOT / 'build' / ('build_' + PROFILE))
    parser.add_argument('--output', type=Path, default=ROOT / 'out' / 'release')
    args = parser.parse_args()
    sources = source_files()
    check_build(args.build, sources)
    match = re.search(rb'^#define ATC_VERSION "([\w.-]+)"', sources['src/Version.h'], re.M)
    require(match, 'Missing firmware version in src/Version.h')
    version = match[1].decode()
    binaries = firmware(args.build, version)
    print(f"Application {len(binaries['Tower-Control.bin']):,} of {0x300000:,} bytes")
    binaries.update({k: v for k, v in sources.items() if k in GUIDES or k.startswith('assets/')})
    binaries['SHA256SUMS.txt'] = checksums(binaries)
    args.output.mkdir(parents=True, exist_ok=True)
    base = f'Tower-Control-{version}'
    board = base + '-JC4827W543'
    fw = args.output / (board + '.zip')
    src = args.output / (base + '-source.zip')
    archive(fw, board, binaries)
    archive(src, SKETCH, sources)
    manifest = args.output / (base + '-SHA256SUMS.txt')
    manifest.write_bytes(checksums({p.name: p.read_bytes() for p in (fw, src)}))
    print(manifest)


if __name__ == '__main__':
    main()
