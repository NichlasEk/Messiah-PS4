# Observed formats in the supplied GOG installation

Validated 2026-11-08 against the locally extracted `setup_messiah.exe`.
Installer identity is saved in ignored `artifacts/installer.sha256`; the full
file manifest is `artifacts/inventory.json`. These observations are specific to
that dataset, not guarantees for every release. Original files remain untouched.

## IDX / DTA pairs

All three IDX files consist of 128-byte records. A NUL-terminated ASCII name
starts at byte 0. Its maximum field capacity is not established: bytes between
the terminating NUL and byte 120 are opaque metadata, not assumed padding.
Two little-endian uint32 values at record offsets 120 and 124 give the byte
offset and length in the corresponding DTA file.

| Pair | Records | Validation |
| --- | ---: | --- |
| pc/anim | 1076 | Every range in bounds, contiguous, covers DTA exactly |
| pc/sound/espeek | 1102 | Same, plus RIFF/WAVE signatures and declared lengths |
| pc/sound/seffx | 480 | Same, plus RIFF/WAVE signatures and declared lengths |

The animation records have SKE names, but their contents are not decoded yet.
WAV checks validate the container header and length, not all inner chunks or
playback. Unknown index metadata is particularly significant for animation.
No archive extraction or executable execution is needed for these checks.

## SCN scene references

All eight SCN files match an 8-byte header followed by N 36-byte records:

- Header: little-endian uint16 count, uint16 value 127, opaque uint32.
- Record +0: uint16 ID; +2: uint16 owner flags. All supplied flags are zero,
  which previously made these appear to be one sequential uint32 index.
- +4: 16-byte NUL-terminated model filename; +20/+21: initial spawn/load
  selection; +22/+23: enabled/loaded state used by collision traversal.
- +24..27: partially opaque bytes. Original initialization writes +25=255.
- +28/+32: disk words replaced by model/next pointers in the original loader.
  The native reader preserves them as opaque integers and never dereferences them.
- File length equals `8 + count * 36` for every tested file.
- All 319 references resolve case-insensitively under `pc/3dxprj`.

Native `messiah_scn_open/entry/initial` preserve the disk bytes. Initial state
clears runtime loaded, retains enabled, and supports the original optional
single-scene spawn/load override. Links are indices in file order, terminated
by SIZE_MAX. Original 48101d..481058 was checked without hooks for all 319
records under three selections (957 cases). Actual resource loading and spawn
activation are separate steps; opening a scene file does not enable its rooms.

This maps scenes to files. It does not recover mesh vertices, transforms,
portals, collision or geometry from the 3DX payloads. DCR actor geometry and
STM/PIK formats remain undecoded.

## Standard images

All 122 TGA files were fully loaded using the locally installed Pillow decoder:
46 RGB and 76 paletted images; zero decoding errors. This is host-side image
loading, not PS4 texture upload or a rendered scene. The proprietary texture
families still need independent investigation.

## Scripts and executable

127 `.h`, `.hxx`, and `.spt` files under MessiahScripts were surveyed after
removing comments and quoted strings. Call-shaped tokens include declarations,
control flow, subroutines and engine-facing operations. These are lexical counts,
not a parser, opcode table, or measured coverage of engine functionality.

The supplied MessiahD3D.exe imports DINPUT, DDRAW, WINMM, KERNEL32, USER32,
GDI32, ADVAPI32 and ole32. The PE inventory identifies x86 (`0x14c`).
This installation has no MessiahGlide3x.exe. Static DLL imports do not inventory
all dynamically loaded libraries or establish what is required on every path.
Raw objdump output remains local in `artifacts/pe-imports.txt`.

## Reproduce

```sh
python3 tools/probe.py media/extracted/app > artifacts/formats.json
python3 -m unittest discover -s tests -v
```

The probe is read-only and writes JSON to stdout. Use it only on the trusted,
stationary local installation. Its output contains filenames and stays ignored.
It fails on malformed known layouts and reports missing scene models separately.
The six synthetic unit tests cover inventory and format parsing, including
truncation, out-of-bounds spans and invalid record names/indices.

Next: trace the executable's 3DX/DCR loading code and compare multiple files;
identify a static vertex/index stream before implementing a PC mesh viewer.

## PIK native decoder update

The earlier undecoded-format note is historical. `messiah_pik_frame` now
decodes selected PIK frames with original repeat/literal/zero behavior.
218 real frames across41 files match the original row decoder; `hurly.pik`
is rejected because original decoding reads beyond its20101-byte file.
Byte output uses the shared `pc/fx/palette/Explo.PAL`. Native RGB555-to-RGB24
conversion now matches original425f60 for all65536 words and the actual palette.
Alpha/blend state and GPU upload remain unimplemented. See `docs/SCRIPT-RUNTIME.md` for evidence.
