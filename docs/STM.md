# STM external textures — 2026-11-09

The 112 external texture references across the supplied 319 3DX files resolve
to 67 local STM files. All reference dimensions agree with their STM headers.
These are paletted frame sequences, not single images. The diagnostic viewer
and set exporter now use frame zero by default, replacing magenta placeholders
when a referenced sequence is available. Viewer option `--texture-frame 100`
selects another frame, modulo each sequence's length. Opt-in diagnostic playback is now available; see [playback research](TEXTURE-PLAYBACK.md).
Original frame timing is not established. Transparency and original visual parity
remain unverified.

## Observed format

This layout is inferred from local file structure and exhaustive decoding,
now also supported by static inspection of the original runtime decoder; see
[executable evidence](TEXTURE-PLAYBACK.md).
All integers in the header/table are little-endian uint32:

| Offset | Field |
| --- | --- |
| 0 | Number of frames N |
| 4, 8 | Width, height |
| 12 | Pixel-stream base |
| 16 | Palette offset, equal to 20 + 4*N |
| 20 | N offsets relative to pixel-stream base; first is zero |

A 768-byte RGB palette follows the offsets. Pixel-stream base is palette offset
plus 768. EOF bounds the last frame. Each frame expands independently:
positive signed-byte counts copy that many following literal bytes; negative
counts repeat the next byte abs(count) times. Neither case adds one. Zero
counts are rejected. Every frame must consume its exact encoded range and
expand to width*height palette indices. The decoder rejects invalid offsets,
truncated runs, oversize output and dimensions above a 16-million-pixel limit.

3DX external name blocks are preserved as `external_data`. Observed references
are NUL-terminated `PC\3DXPRJ\NAME.STM` strings. Resolution is case-insensitive
within the model's directory; traversal, absolute names, ambiguous matches and
symlinks outside that directory are rejected. Missing/invalid sequences retain
a placeholder and an explicit error in export/viewer reports.

## Evidence and reproduction

```sh
python3 tools/stm.py media/extracted/app/pc/3dxprj > artifacts/stm-audit-new.json
python3 tools/interactive_viewer.py media/extracted/app/pc/3dxprj/Acs02.3dx --texture-frame 100
python3 -m unittest discover -s tests -v
```

All 26,485 frames in all 67 files decode with exact input/output bounds.
Local reports: `artifacts/stm-validation.json`, `artifacts/stm-references.json`.
Acs02's material 17 resolves to DANCE2.STM (369 frames), material 62 to
PIMPRIDE.STM (428 frames). A 30-frame llvmpipe run at texture frame 100 passes
orbit/zoom assertions and reports zero placeholders; screenshot/report are
`artifacts/interactive-stm100.png` and `.json`. Independently decoded frame-100
images were inspected: DANCE2 is dark silhouette artwork, PIMPRIDE a face graphic.
This supports coherent decoding, not timing, transparency, or color parity.
All game data and generated images remain local and ignored by Git.
