# Textured initial-pose sets — 2026-11-09

The PC diagnostic renderer now combines all objects in a 3DX set, with embedded
paletted textures. It exports OBJ/MTL and PNG textures for external inspection.
This is a research viewer, not the game engine or a PS4 build.

## Evidence

Static inspection uses the same exact executable SHA-256 recorded in `3DX.md`.
Object initial position is the three floats at +0x10, rotation is nine floats
at +0x30. The loader copies these to the active transform at +0x90/+0x9c.
The matrix composition at 0x4670e0 and vertex transform around 0x4838ed use a
row-vector convention: world[j] = position[j] + sum(vertex[k] * matrix[k*3+j]).
Runtime animation may change these values; the exporter uses initial values only.

Triangle UV pairs start at record +15; the signed material index is at +39.
Quad UV pairs start at +20; material index is at +52. Quad conversion in the
original executable maps (0,1,3) and (1,2,3), preserving the matching UV pairs.
All 259,468 source polygon material indices resolve within their set's list.

The tail parser follows the loader's opaque motion/reference blocks, variable
trigger payloads, other fixed-size metadata, then texture records. Trigger flags
and payload sizes follow 0x41d1e0, with conditional 152-byte and variable blocks.
Texture descriptors are 56 bytes (0x41de30): width/height/depth at +20/+22/+24,
signed palette index at +34, kind byte at +54. Kinds 1,17,21,25 reference external
resources and carry a variable name block whose size is at +48.
Palette records are 8 bytes each, followed by 768 bytes per palette.
The pixel block size comes from file header +0x30. Static texture storage is
sequential; 0x41e290–0x41e2f2 advances according to dimensions and bit depth.
8-bit embedded textures and selected static frames from [STM sequences](STM.md)
are decoded for rendering; unsupported resources use magenta placeholders. All textures in this corpus specify 8 bits.

319/319 files pass parsing to exact EOF, pixel bounds, palette bounds, geometry
counts and material references. There are 8,330 texture records, including 112
external references (counts include repeated resources, not unique images).
Full local evidence: `artifacts/3dx-textures-validation.json`.

## Visual checks

The generated previews were inspected directly:

- `artifacts/acsvent-set/preview.png`: six objects, two embedded textures;
  a connected ventilation assembly.
- `artifacts/acs08-set-v2/preview.png`: seven objects, eight embedded textures;
  connected industrial wall/door/floor geometry. Fixed projected bounding-box
  centering after the first preview clipped the image.
- `artifacts/acs02-set/preview.png`: 121 objects, 63 textures, 2,994 triangulated
  faces; two external texture placeholders. Coherent large industrial set.

These are orthographic, two-sided, opaque, unlit CPU renders. Palette RGB order,
UV orientation, axis presentation and initial poses have not been compared to an
original-game reference capture. Animated materials, transparency, engine lighting,
visibility rules and collision remain absent. Structural consistency and coherent
images do not establish original visual fidelity.

## Reproduce

Requires local Python, NumPy and Pillow. The exporter creates a new output
directory and refuses to overwrite an existing one. Exported game assets stay
under ignored `artifacts/` and are not committed.

```sh
python3 tools/audit_3dx.py media/extracted/app/pc/3dxprj > artifacts/3dx-textures-validation.json
python3 tools/view_set.py media/extracted/app/pc/3dxprj/Acs02.3dx artifacts/acs02-new --azimuth 125 --elevation 30
python3 -m unittest discover -s tests -v
```

18 tests pass, including transform orientation/translation, truncated resources,
palette bounds, pixel bounds and a depth test that gives identical output for
reversed triangle submission order. Matplotlib remains optional for `view_mesh.py`.

Next: compare one set against the original executable, establish camera/up axis,
material transparency and UV orientation, then add interactive navigation. Treat
PS4 renderer integration and the DCR/animation/script runtime as separate gates.
