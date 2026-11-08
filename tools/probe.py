#!/usr/bin/env python3
"""Validate observed IDX/DTA and SCN layouts against a local installation."""
import argparse
from collections import Counter
import json
from pathlib import Path
import re
import struct
from formats import read_index, read_scene


def probe(root):
    report = {'indexes': [], 'scenes': [], 'script_survey': {}, 'errors': []}
    files = {p.relative_to(root).as_posix().lower(): p for p in root.rglob('*') if p.is_file()}
    for key, path in sorted(files.items()):
        try:
            if key.endswith('.idx'):
                payload = files[key[:-4] + '.dta']
                entries = read_index(path.read_bytes(), payload.stat().st_size)
                contiguous = all(e['offset'] == (entries[i-1]['offset'] + entries[i-1]['size'] if i else 0)
                                 for i, e in enumerate(entries))
                wav_count = 0
                with payload.open('rb') as stream:
                    for entry in entries:
                        if entry['name'].lower().endswith('.wav'):
                            stream.seek(entry['offset'])
                            h = stream.read(min(12, entry['size']))
                            if len(h) != 12 or h[:4] != b'RIFF' or h[8:] != b'WAVE' or struct.unpack_from('<I', h, 4)[0] + 8 != entry['size']:
                                raise ValueError('WAV boundary mismatch')
                            wav_count += 1
                report['indexes'].append({'path': key, 'entry_count': len(entries),
                    'contiguous': contiguous, 'covers_payload': contiguous and entries[-1]['offset'] + entries[-1]['size'] == payload.stat().st_size,
                    'validated_wave_headers': wav_count, 'entries': entries})
            elif key.endswith('.scn'):
                scene = read_scene(path.read_bytes())
                missing = [e['name'] for e in scene['entries'] if 'pc/3dxprj/' + e['name'].lower() not in files]
                report['scenes'].append({'path': key, 'missing_models': missing, **scene})
        except (ValueError, KeyError, UnicodeError, OSError) as error:
            report['errors'].append({'path': key, 'error': str(error)})
    # Lexical survey only: strip strings/comments before counting call-shaped tokens.
    tokens = Counter()
    script_count = 0
    scrub = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|//[^\n]*|/\*.*?\*/', re.S)
    for key, path in sorted(files.items()):
        if key.startswith('messiahscripts/') and path.suffix.lower() in {'.h', '.hxx', '.spt'}:
            script_count += 1
            source = scrub.sub(' ', path.read_text(encoding='latin1'))
            tokens.update(re.findall(r'\b([A-Za-z_]\w*)\s*\(', source))
    report['script_survey'] = {'file_count': script_count, 'call_shaped_tokens': dict(tokens.most_common()),
        'note': 'Lexical counts include control syntax and declarations; not a VM opcode or engine API inventory.'}
    return report


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('installation', type=Path)
    args = parser.parse_args()
    if not args.installation.is_dir():
        parser.error('installation directory missing')
    report = probe(args.installation)
    print(json.dumps(report, indent=2))
    raise SystemExit(bool(report['errors']))
