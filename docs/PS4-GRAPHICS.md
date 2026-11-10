# Native Vulkan/OpenGNM graphics bring-up

This is a separate graphics diagnostic, not the playable PC prototype and not
a complete PS4 port. It currently draws City1 geometry with diagnostic colors
and depth testing. Textures, Bob, collision and gameplay are not connected yet.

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

Validation: host Vulkan capture (110 meshes, 6408 vertices) passes the Khronos
validation layer. shadPS4 0.18.0 revision e3ce810 starts the SELF, displays the
same room geometry and runs hundreds of frames. Captured image inspected;
colors differ because host UNORM and PS4 SRGB outputs differ. No physical PS4
result or package installation has been verified. The emulator reports several
stub/library warnings; the capture and app frame log are the rendering evidence.
