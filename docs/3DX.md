# 3DX local-space geometry milestone

2026-11-08. The reader was derived by static inspection of the supplied
MessiahD3D.exe, SHA-256
`4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1`.
Addresses below are preferred virtual addresses for that exact executable,
not addresses to use against a running process. No game code was executed.
Disassembly and decoded original assets remain ignored and local.

## Loader evidence

The scene-loading path at 0x481003 reads a 128-byte header. The state machine
at 0x41f5b0 seeks past it at 0x41ffa7 and dispatches sequential readers:

| Reader | Observed serialized data |
| --- | --- |
| 0x41d0e0 | header uint16 at 0x16 times 152 bytes |
| 0x41d4f0 | uint16 at 0x24 times 16-byte groups; per group count at +0 gives 28-byte records; each record byte +18 gives count of 4-byte references; group flag +8 bit 0 adds 280 bytes per record |
| 0x41d650 | if header +0x54 nonzero: 32-byte grid header, then product of uint32 fields +16/+20/+24 times 4 bytes |
| 0x41d6d0 | header uint16 +2 times 248-byte object records |
| 0x41d920 | 40-byte geometry descriptor per non-shared object; shared marker is object uint32 +0xd8 |
| 0x41d9d0 | descriptor uint32 +0 times 12-byte XYZ float vertices |
| 0x41da70 | descriptor uint32 +4 times 55-byte triangle records |
| 0x41db00 | descriptor uint32 +8 times 68-byte quad records |

The first three/four uint16 fields of the polygon records are vertex indices.
The quad splitting path around 0x4c5c0a and 0x4c5c6e independently supports
these indices: it produces triangles (0,1,3) and (1,2,3).
The reader keeps polygons intact for OBJ export; it does not interpret UVs or
other polygon fields yet. Serialized pointer fields are never dereferenced.
The remaining trailing sections are explicitly unparsed.

## Corpus validation

All 319 supplied 3DX files pass bounded parsing, finite-coordinate checks,
per-object polygon index bounds and aggregate count checks against the header.
Results: 13,559 objects, 341,564 vertices, 190,341 triangles, 69,127 quads.
No shared-object markers were present in this corpus. Shared objects are marked
unsupported for viewing; resolving their referenced geometry remains future work.
These checks establish structural consistency, not complete visual fidelity.

A local-space preview of Acs02.3dx object 2 (Duct03X) was rendered and visually
inspected: a coherent duct mesh with 32 vertices, 24 triangles and 12 quads.
No comparison against an original-game screenshot has been performed.

## Run

Parsing/auditing and OBJ export use Python's standard library. PNG previews and
interactive viewing additionally require Matplotlib (available on the local host).

```sh
python3 tools/audit_3dx.py media/extracted/app/pc/3dxprj > artifacts/3dx-validation.json
python3 tools/view_mesh.py media/extracted/app/pc/3dxprj/Acs02.3dx --object 2
python3 tools/view_mesh.py media/extracted/app/pc/3dxprj/Acs02.3dx --object 2 --obj artifacts/duct03x.obj --png artifacts/duct03x.png
python3 -m unittest discover -s tests -v
```

Omitting output flags opens Matplotlib's interactive plot on a host with a GUI
backend. The headless PNG path was tested; GUI interaction was not tested.
Output files use exclusive creation to avoid overwriting prior exports; choose
new names for repeated runs. Keep all derived assets in ignored directories.

Next: establish object transform orientation and polygon UV/material fields,
then render a complete textured set on PC. DCR actors, animation decoding,
script runtime and PS4 rendering remain separate unfinished tasks.
