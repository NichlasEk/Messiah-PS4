# Native model preview (PC only)

Build with the existing host viewer configuration:

```sh
cmake -S . -B build/viewer-host -DMESSIAH_BUILD_HOST_VIEWER=ON
cmake --build build/viewer-host --target messiah_model_viewer
```

From the repository root, using the local installation:

```sh
build/viewer-host/messiah_model_viewer \
  media/extracted/app/pc/actors/bob/Mod/Test/bob.dcr \
  media/extracted/app/pc/actors/bob/Mod/Test/BOB.000max \
  media/extracted/app/pc/anim.idx \
  media/extracted/app/pc/anim.dta \
  'PC\ACTORS\BOB\XXX\BBRNIDLE.SKE' \
  300 artifacts/bob-preview.bmp \
  media/extracted/app/Messiah.cmp 1439
```

The preview stops after 300 rendered frames. The optional snapshot argument
saves its final frame as a BMP. The trailing CMP path and actor ID are optional
as a pair, after the snapshot. They resolve the actor's real model definition
and resource scale/material flags; the model path must match its serialized path (ignoring
case and slash direction). Without CMP/actor inputs, material flags remain zero
and color keying is disabled, with resource scale one. Frame limits are 1–36000; the default is 300. Escape
or closing the window stops early. Left/right rotate by ten degrees; Space
pauses animation. For a headless check, prefix the command with `xvfb-run -a`.

The renderer loads the owned model/cache, evaluates the native skeleton, builds
a posed mesh, converts the seven indexed RGB cache textures to RGBA using
the verified original palette conversion, and draws triangles
with their material part mapping. It uses an orthographic diagnostic camera,
no lighting or culling and runtime animation flags zero. Model loading uses
the CMP header resource scale (Bob: 0.1). Pose evaluation uses prepared model
height divided by the animation reference height (Bob idle: 534.803 / 534.803
= 1), separately from resource scale and actor core scale. The latter is not
yet applied as a world transform. Animation
advances half a row per rendered frame with a minimum 16 ms frame interval;
this is not the original game's timing or root-motion integration.

This is a PC OpenGL preview, not a PS4 executable or gameplay implementation.
Full-detail shared-part seams include endpoint overrides and closing UV.
The palette conversion makes every entry opaque. For an actor with header-class
bit0x10, the original loader selects material flag0x80; the normal render-state
branch enables color keying unless its global disable override is nonzero.
The original indexed atlas conversion discards alpha and quantizes RGB to555;
the upload sets packed zero as the key. Thus all three source RGB channels below
eight qualify, regardless of palette index. Bob actor1439 resolves to header157,
class0x00102010, and enables this rule for all its material parts.

The preview expresses this key as per-texel alpha and uses OpenGL alpha testing
at0.5 with linear filtering. That filtering is a diagnostic approximation,
not verified Direct3D edge parity; RGB stays at full palette precision. Atlas
packing, mipmapping, other blend modes, normals, lighting, LOD and one-row
animations remain incomplete. The abdomen slit is closed and the keyed Bob
captures no longer have the opaque black wing background. Arm/hand appearance
and remaining visual differences still need investigation. The bounded
300-frame run establishes rendering and changing poses, not visual parity.

Verification follows original442350 loader flag selection,407b47 render state
(including cached-state suppression),40bd55 surface color key, and complete
425f60 indexed-to-RGB555 atlas transfer. Reproduce the local oracle checks with
`tools/check_model_color_key.py` and `tools/check_dcr_indexed_555.py`; both take
the local executable and a shared library containing dcr.c/dcr_model.c.

Keep screenshots, caches and game data under the ignored local artifact/media
folders. The viewer does not distribute or embed original game resources.

Resource scale copying and animation height division are checked against
original442327 and46d6dc by `tools/check_pose_scale.py` (8192 cases). The
native helper rejects nonfinite or near-zero reference heights; the original
near-zero diagnostic path is excluded from the equivalence claim.

With CMP inputs, the preview also initializes the actor's script state and owned
local variables, then creates its private model instance borrowing the loaded
resource. Diagnostic quality index0 selects header capacity+3c (indices1/2 map
to+3e/+40); Bob uses18400, yielding17664 records,22080 vectors and13248 indices.
The instance is destroyed before the shared resource. Rendering still uses the
separate owned posed mesh; these private work buffers are not submitted to the
renderer yet. No actor registry, scheduler or gameplay activation is implied.
`tools/check_model_instance.py` checks512 constructor cases against original
442510, including all three capacity selectors and the no-node buffer skip.
