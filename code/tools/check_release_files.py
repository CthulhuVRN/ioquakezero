import argparse
import sys

REQUIRED = (
    'ioquakelive-linux-x86_64.zip',
    'ioquakelive-linux-arm64.zip',
    'ioquakelive-windows-x64.zip',
    'ioquakelive-windows-arm64.zip',
    'ioquakelive-macos-arm64.zip',
    'ioquakelive-macos-x86_64.zip',
)


def listed_files(text):
    names = set()
    for line in text.splitlines():
        parts = line.split()
        if parts:
            names.add(parts[0])
    return names


def missing_files(text):
    names = listed_files(text)
    return [name for name in REQUIRED if name not in names]


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument('files_txt')
    args = parser.parse_args(argv)
    with open(args.files_txt, encoding='utf-8') as handle:
        text = handle.read()
    missing = missing_files(text)
    if missing:
        print('missing: ' + ', '.join(missing))
        return 1
    print('complete')
    return 0


if __name__ == '__main__':
    sys.exit(main())
