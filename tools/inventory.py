#!/usr/bin/env python3
"""Read-only local game inventory. No extraction, execution or network access."""
import argparse
from collections import Counter
import hashlib
import json
import os
from pathlib import Path
import stat
import struct

SAMPLE_LIMIT = 1024 * 1024


def inspect_file(path):
    # Refuse symlinks and special files, including a symlink swapped in after walk.
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, 'rb') as stream:
        before = os.fstat(stream.fileno())
        if not stat.S_ISREG(before.st_mode):
            raise ValueError('not a regular file')
        digest = hashlib.sha256()
        sample = stream.read(SAMPLE_LIMIT)
        digest.update(sample)
        size = len(sample)
        for chunk in iter(lambda: stream.read(SAMPLE_LIMIT), b''):
            digest.update(chunk)
            size += len(chunk)
        after = os.fstat(stream.fileno())
    if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns) or size != after.st_size:
        raise ValueError('file changed while reading')
    kind = 'unknown'
    for magic, label in [(b'MZ', 'DOS/PE candidate'), (b'RIFF', 'RIFF'),
                         (b'OggS', 'Ogg'), (b'PK\x03\x04', 'ZIP candidate'),
                         (b'BM', 'BMP candidate')]:
        if sample.startswith(magic):
            kind = label
            break
    result = {'size': size, 'sha256': digest.hexdigest(), 'signature': kind}
    if sample.startswith(b'MZ') and len(sample) >= 64:
        offset = struct.unpack_from('<I', sample, 0x3c)[0]
        if offset + 24 <= len(sample) and sample[offset:offset + 4] == b'PE\0\0':
            machine, sections = struct.unpack_from('<HH', sample, offset + 4)
            result['pe'] = {'machine': hex(machine), 'section_count': sections}
    if path.suffix.lower() in {'.h', '.hxx', '.spt'}:
        result['script_candidate'] = {
            'sample_bytes': len(sample), 'sample_complete': size == len(sample),
            'nul_bytes': sample.count(b'\0'), 'newline_count': sample.count(b'\n'),
            'note': 'Extension-based candidate only; no grammar or VM identified.'}
    return result


def inventory(root):
    root = Path(root)
    if root.is_symlink() or not root.is_dir():
        raise ValueError('input must be a real installation directory')
    rows, skipped, errors = [], [], []
    def walk_error(error):
        errors.append({'path': os.path.relpath(error.filename, root),
                       'error': type(error).__name__})
    for directory, dirs, files in os.walk(root, followlinks=False, onerror=walk_error):
        base = Path(directory)
        for name in sorted(dirs[:]):
            item = base / name
            if item.is_symlink() or name == '.git':
                dirs.remove(name)
                skipped.append(item.relative_to(root).as_posix())
        dirs.sort()
        for name in sorted(files):
            item = base / name
            relative = item.relative_to(root).as_posix()
            if item.is_symlink():
                skipped.append(relative)
                continue
            try:
                rows.append({'path': relative, **inspect_file(item)})
            except (OSError, ValueError) as error:
                errors.append({'path': relative, 'error': type(error).__name__})
    extensions = Counter(Path(row['path']).suffix.lower() or '<none>' for row in rows)
    names = {Path(row['path']).name.lower() for row in rows}
    return {'schema_version': 1, 'file_count': len(rows),
            'total_bytes': sum(row['size'] for row in rows),
            'extensions': dict(sorted(extensions.items())),
            'markers': {name: name in names for name in
                        ['messiah.cmp', 'messiahd3d.exe', 'messiahglide3x.exe']},
            'files': sorted(rows, key=lambda row: row['path']),
            'skipped': sorted(skipped), 'errors': errors}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('installation', type=Path)
    args = parser.parse_args()
    try:
        report = inventory(args.installation)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(json.dumps(report, indent=2, ensure_ascii=True))
    return 1 if report['errors'] else 0


if __name__ == '__main__':
    raise SystemExit(main())
