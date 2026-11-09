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
  300 artifacts/bob-preview.bmp
```

The preview stops after 300 rendered frames. The optional last argument saves
its final frame as a BMP. Frame limits are 1–36000; the default is 300. Escape
or closing the window stops early. Left/right rotate by ten degrees; Space
pauses animation. For a headless check, prefix the command with `xvfb-run -a`.

The renderer loads the owned model/cache, evaluates the native skeleton, builds
a posed mesh, converts the seven indexed RGB cache textures to RGBA using
the verified original palette conversion, and draws triangles
with their material part mapping. It uses an orthographic diagnostic camera,
no lighting or culling, runtime animation flags zero, and scale one. Animation
advances half a row per rendered frame with a minimum 16 ms frame interval;
this is not the original game's timing or root-motion integration.

This is a PC OpenGL preview, not a PS4 executable or gameplay implementation.
Full-detail shared-part seams include endpoint overrides and closing UV.
The palette conversion makes every entry opaque, including black/index zero;
transparency must come from later upload/draw rules. Those rules, normals,
lighting, LOD, and one-row animations
remain incomplete. The open abdomen seam in the initial Bob capture is now
closed; dark wing edges and other visual differences still need investigation. The bounded
300-frame run establishes rendering and changing poses, not visual parity.

Keep screenshots, caches and game data under the ignored local artifact/media
folders. The viewer does not distribute or embed original game resources.
