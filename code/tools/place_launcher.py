import argparse
import hashlib
import os
import shutil
import sys
import tarfile
import time
import urllib.error
import urllib.request
import zipfile

FILES_ROOT = 'https://pub-ad23407a3c15497799842a38688c8ab4.r2.dev'

ASSETS = {
    'windows-x64':  'ioquakelive-setup-windows-x64.exe',
    'windows-arm64': 'ioquakelive-setup-windows-arm64.exe',
    'linux-x86_64': 'ioquakelive-setup-linux-x86_64.tar.gz',
    'linux-arm64':  'ioquakelive-setup-linux-arm64.tar.gz',
    'macos-arm64':  'ioquakelive-setup-macos.zip',
    'macos-x86_64': 'ioquakelive-setup-macos-x86_64.zip',
}

LICENSE_NAME = 'ioquakelive-launcher-OFL.txt'
BACKGROUND = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'content', 'launcher', 'launcher.jpg')

ENGINES = {
    'windows-x64':  'engine-windows-x64',
    'windows-arm64': 'engine-windows-arm64',
    'linux-x86_64': 'engine-linux-x86_64',
    'linux-arm64':  'engine-linux-arm64',
    'macos-arm64':  'engine-macos-arm64',
    'macos-x86_64': 'engine-macos-x86_64',
}


def published(name):
    return name.replace('ioquakelive-setup', 'ioquakezero-setup')


def get(url):
    req = urllib.request.Request(f'{url}?t={int(time.time())}', headers={'User-Agent': 'ioquakelive-ci'})
    with urllib.request.urlopen(req, timeout=300) as r:
        return r.read()


def launcher_version(version, channel):
    try:
        get(f'{FILES_ROOT}/launcher/v{version}/files.txt')
        return version
    except urllib.error.HTTPError as e:
        if e.code not in (403, 404):
            raise
    try:
        return get(f'{FILES_ROOT}/launcher/{channel}.txt').decode('utf-8').strip()
    except urllib.error.HTTPError as e:
        raise SystemExit(f'no launcher for {version} and no {channel}.txt on R2 ({e.code})')


def asset_keys(engines):
    return [key for key in ASSETS
            if os.path.isdir(os.path.join(engines, ENGINES[key]))]


def fetch_assets(stage, version, keys=None):
    if keys is None:
        keys = list(ASSETS)
    root = f'{FILES_ROOT}/launcher/v{version}'
    listed = {}
    for line in get(f'{root}/files.txt').decode('utf-8').splitlines():
        parts = line.split()
        if len(parts) == 3:
            listed[parts[0]] = (int(parts[1]), parts[2])
    os.makedirs(stage, exist_ok=True)
    for name in [ASSETS[key] for key in keys] + [LICENSE_NAME]:
        if name not in listed:
            raise SystemExit(f'launcher {version} does not list {name}')
        data = get(f'{root}/{name}')
        size, digest = listed[name]
        if len(data) != size or hashlib.sha256(data).hexdigest() != digest:
            raise SystemExit(f'{name} from launcher {version} does not match its files.txt')
        with open(os.path.join(stage, name), 'wb') as f:
            f.write(data)
        print(f'  {name} from launcher {version}')
    return stage


def license_text(stage):
    with open(os.path.join(stage, LICENSE_NAME), 'rb') as f:
        return f.read()


def place(stage, engines, text, keys=None):
    if keys is None:
        keys = list(ASSETS)
    for key in keys:
        name = ASSETS[key]
        dest = os.path.join(engines, ENGINES[key])
        if not os.path.isdir(dest):
            print(f'  no {ENGINES[key]}, skipping')
            continue
        src = os.path.join(stage, name)
        if key.startswith('windows'):
            shutil.copyfile(src, os.path.join(dest, 'ioquakelive-launcher.exe'))
            with open(os.path.join(dest, LICENSE_NAME), 'wb') as f:
                f.write(text)
        elif key.startswith('linux'):
            with tarfile.open(src) as t:
                t.extractall(dest, filter='data')
            os.chmod(os.path.join(dest, 'ioquakelive-launcher'), 0o755)
        else:
            root = os.path.realpath(dest)
            with zipfile.ZipFile(src) as zf:
                for zi in zf.infolist():
                    parts = zi.filename.split('/')
                    path = os.path.realpath(os.path.join(dest, *parts))
                    if zi.filename.startswith('/') or '..' in parts or '\\' in zi.filename or not path.startswith(root + os.sep):
                        raise SystemExit(f'{name} has an unsafe path: {zi.filename}')
                    if zi.is_dir():
                        os.makedirs(path, exist_ok=True)
                        continue
                    os.makedirs(os.path.dirname(path), exist_ok=True)
                    with open(path, 'wb') as f:
                        f.write(zf.read(zi))
                    mode = (zi.external_attr >> 16) & 0o777
                    if mode:
                        os.chmod(path, mode)
            with open(os.path.join(dest, LICENSE_NAME), 'wb') as f:
                f.write(text)
        os.makedirs(os.path.join(dest, 'baseq3'), exist_ok=True)
        shutil.copyfile(BACKGROUND, os.path.join(dest, 'baseq3', 'launcher.jpg'))
        print(f'  {name} -> {ENGINES[key]}')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--engines', required=True)
    ap.add_argument('--output', required=True)
    ap.add_argument('--version', required=True)
    ap.add_argument('--channel', choices=['latest', 'preview'], required=True)
    args = ap.parse_args()

    keys = asset_keys(args.engines)
    if not keys:
        raise SystemExit(f'no recognised engine directories found under {args.engines}')

    os.makedirs(args.output, exist_ok=True)
    stage = os.path.join(args.output, '.launcher')
    if os.path.isdir(stage):
        shutil.rmtree(stage)
    fetch_assets(stage, launcher_version(args.version, args.channel), keys)
    place(stage, args.engines, license_text(stage), keys)
    for key in keys:
        name = ASSETS[key]
        out = os.path.join(args.output, published(name))
        shutil.move(os.path.join(stage, name), out)
        print(f'  {published(name)} ({os.path.getsize(out)} bytes)')
    shutil.rmtree(stage)


if __name__ == '__main__':
    sys.exit(main())
