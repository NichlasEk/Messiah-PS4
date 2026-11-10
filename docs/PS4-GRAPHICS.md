# Native Vulkan/OpenGNM graphics bring-up

This is a separate graphics diagnostic, not the playable PC prototype and not
a complete PS4 port. It draws City1 geometry with81 embedded original textures, perspective UVs
and depth testing. Bob, collision and gameplay are not connected yet. Only
8-bit embedded textures are currently accepted; external animated STM textures
and material special effects remain unsupported.

Build the host offscreen comparison:

```sh
cmake -S . -B build/gpu-host -DMESSIAH_BUILD_GPU_SCENE=ON -DMESSIAH_BUILD_TESTS=OFF
cmake --build build/gpu-host -j2
VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation \
  build/gpu-host/native/ps4/messiah_gpu_scene \
  media/extracted/app/pc/3dxprj/S1R4.3dx artifacts/vulkan-scene.ppm
```

Build OpenOrbis ELF and SELF:

```sh
./tools/build-ps4-graphics.sh
```

Output: `build/gpu-ps4/runtime/eboot.bin`. This is **not a PKG**. The script
uses `OO_PS4_TOOLCHAIN`, `PS4_STACK` and `CREATE_FSELF` overrides. Default stack
is the existing local `../ScummVM-PS4/.tools/opengnm-stack`; it is read-only.
Requires its Vulkan-Headers, OpenGNM, Vulkan-PS4 and PSBC archives, plus local
OpenOrbis SDK and glslangValidator. No sibling source or build is changed.

On PS4 the diagnostic reads `/data/messiah/pc/3dxprj/S1R4.3dx`, with a fallback
to `/app0/S1R4.3dx` for isolated testing. Right stick orbits the camera, left
stick moves the camera target without collision, Options exits. Neither stick
controls Bob in this diagnostic. No commercial game files are packaged.

The local ICD ignores the return value of its flip helper, so the app wraps
that helper and fails on submission/status errors. Each flip waits for its
own serial/current-buffer confirmation; the next acquired buffer is checked
against scanout before rendering. GPU writes are fence-serialized. This is a
correctness-first implementation, not a performance benchmark.

Validation: host Vulkan capture (110 meshes,6408 vertices,81 textures) passes
the Khronos validation layer. shadPS40.18.0 revisione3ce810 starts the SELF,
displays the textured room and runs hundreds of frames. Both paths now use SRGB.
The final1280x720 scene comparison has mean absolute RGB error0.000178/255;
only6pixels differ by more than8 in any channel. This is one static camera,
not universal rendering parity. No physical PS4
result or package installation has been verified. The emulator reports several
stub/library warnings; the capture and app frame log are the rendering evidence.


## Local ICD adaptations and depth regression

The existing ICD rejects nonzero `firstVertex` with fetched vertex attributes.
Each material batch therefore binds its own byte offset and draws from vertex0.
This uses ordinary Vulkan semantics and changes no shared library.

Its depth load-op clear leaves `DB_RENDER_CONTROL` clear bits enabled until
`EndRenderPass`. A near-blue/far-red probe proved that later geometry overwrote
nearer geometry. The app now executes a clear-only pass with depth STORE, ends
it, then executes a compatible LOAD pass for scene draws. Explicit dependencies
preserve color/depth between passes. The probe now passes on host and emulator:
294912 blue pixels and zero red. Do not remove the two-pass setup without
rechecking this probe against the exact linked stack.

```sh
MESSIAH_GPU_DEPTH_CHECK=1 VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation \
  build/gpu-host/native/ps4/messiah_gpu_scene depth artifacts/depth-host.ppm
python3 tools/check-gpu-depth.py artifacts/depth-host.ppm
```

For the SELF, an empty `/app0/depth-check` file selects the same probe without
any game data. Remove it before scene testing. Guest `--env` did not reach the
OpenOrbis `getenv` in the tested emulator; the marker is explicit and reliable.
Run emulator tests from a dedicated working directory containing `user/` to
isolate its profile. `--override-root` selects the app folder, not the profile.
The checked local SELF SHA-256 is
`e5a70e1a004a812e5fa7ff76ce9b40681ea7acdb9da7f052a6dfc184eb9c69ef`.
