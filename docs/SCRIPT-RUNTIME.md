# Script runtime investigation

The supplied compiled `Messiah.cmp` is now structurally readable to exact EOF.
This is a research parser, not a script interpreter: no pointer relocation,
branch reconstruction, command dispatch or game behavior is implemented.

## Reproduce locally

```sh
python3 tools/cmp.py media/extracted/app/Messiah.cmp > artifacts/cmp-layout.json
python3 tools/script_catalog.py media/extracted/app > artifacts/script-catalog.json
python3 -m unittest discover -s tests -v
```

Original data and generated reports stay ignored. Synthetic tests cover every
section, optional payloads, inactive programs, hostile counts, all bytewise
truncations of two composite fixtures, and trailing data rejection.

## Compiled layout

Evidence comes from static inspection of the supplied original executable,
SHA-256 `4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1`.
Addresses below are original virtual addresses, not portable runtime pointers.
Loader `0x4b2e70` and writer `0x4b3040` establish section order. The header is
eleven little-endian u32 values, followed by these serialized sections:

| Header index | Records / payload | Loader evidence |
| --- | --- | --- |
| 0 | count × 264 bytes | main loader |
| 1 | count × 516 bytes | main loader |
| 2 | count × 103 bytes | `0x4b32e0` |
| 3 | 542-byte record, then u32 at +0 bytes | `0x4b3380` |
| 4 | 52-byte record, optional 36 bytes, children and u16 array | `0x4b34c0` |
| 5 | 28-byte record, variables and command program | `0x4b37b0` |
| 6 | 28-byte record, optional command program | `0x4b4050` |
| — | One global 28-byte record, variables and program | `0x4b4140` |
| 7 | count × 256 bytes | `0x4b4320` |
| 8 | byte count | main loader |
| 9 | count of 8-byte headers followed by sized payloads | main loader |
| 10 | byte count | main loader |

Command loader `0x4b39c0` reads 32-byte command and argument records with
flag/type-dependent extra payloads. `tools/cmp.py` expresses the precise offsets
and bounds checks. Numeric histograms deliberately retain field-offset names:
their meanings have not yet been established as VM opcodes or engine APIs.

The local file is 6,572,584 bytes. Its header is
`1954, 90, 32, 165, 1165, 267, 374, 333, 11, 4, 12`.
Parsing consumes all bytes and finds 84,276 command records and 79,822 argument
records. Exact consumption validates this file's serialization structure; it
does not establish execution semantics or support for other editions.

## Source inventory

The lexical inventory finds 128 source files, with 107 potentially reachable
from `char.spt`; all quoted includes resolve and no call parentheses remain
unclosed. It counts 65,438 call-shaped expressions with 271 distinct names.
These include declarations and control constructs, not only engine calls.
Case is retained for symbols; Windows-style include paths resolve without case.

Block-head counts include 267 actor declarations across case spellings, 165
ActorHeader declarations, 32 Light declarations and 90 particle declarations.
These match several CMP header counts, but are correlations only. Action and
subroutine counts differ. The inventory does not expand macros or evaluate
conditional compilation, so it cannot yet prove compiled coverage.

## Next implementation gate

Trace command dispatch and variable/branch relocation in the original loader;
map a small deterministic program to source and reproduce its behavior in a
bounded host interpreter before implementing gameplay engine services. Actor
deformation, collision, audio and possession remain separate runtime work.

Original-game reference testing has reached the main menu in isolated Wine,
but gameplay is unverified. Later automatic attempts encountered changing
startup dialogs and black frames; Wine logged EGL/DRI errors. A software-render
capture showed the resolution dialog. Future tests must inspect each dialog
before injecting input. These results do not establish a game-runtime crash.
Temporary Wine/Xvfb processes were stopped; no console test was attempted.
