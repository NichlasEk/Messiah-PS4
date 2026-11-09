# Active mission: playable Messiah on PS4

The user explicitly assigned the complete port on 2026-11-09. Continue the
work autonomously through implementation, diagnosis and verification; a PC
asset viewer is an intermediate tool, not completion of this mission.

## Acceptance gates

1. Native, bounded asset loading with corpus verification against research tools.
2. A native host runtime displays a verified scene and implements required
   character, animation, camera, collision, audio and script behavior.
3. The same runtime builds and packages for PS4, using an appropriately licensed
   graphics/platform backend and external user-owned game data.
4. Actual console testing establishes startup, controls, rendering and gameplay.
   Validate a playable opening segment including possession before expanding
   campaign coverage. A complete port requires broader progression/save/load and
   stability checks; one scene or opening segment is not completion.

Preserve original game files and existing sibling projects. Keep proprietary
assets, executables, scripts, generated images and packages local. Commit/push
only scoped project code/docs and validated changes. No original engine source
is available in this investigation; runtime feasibility must be reassessed
against measured script/engine coverage, not assumed from a successful renderer.

## Current evidence and immediate sequence

- PC viewer has decoded 3DX geometry, UVs, textures and diagnostic STM playback.
- Native C library decodes STM and complete supplied 3DX geometry/resources;
  cross-compiles for OpenOrbis and passes differential corpus checks.
- A standalone C SDL/OpenGL host renderer uses that library and matches the
  Python reference screenshot exactly for Acs02. No PS4 rendering yet.
- CMP serialization is structurally decoded to EOF; source includes/call shapes
  are cataloged. VM semantics and execution remain unimplemented. See
  `SCRIPT-RUNTIME.md`; next map dispatch/relocation and a small host program.
- Next: quantify character runtime requirements, establish world
  placement/visibility, and select/link the PS4 graphics backend.
- Scene SCN records are a catalog of 3DX references. Their remaining fields have
  not been identified as world transforms. Resolve placement/visibility before
  combining all sets under an assumption that they share world coordinates.
- Trace original timing and render/material state; retain explicit diagnostic
  modes until game behavior is established.
- In parallel conceptually (not by spawning agents): inventory script VM inputs,
  engine calls and character deformation requirements to identify fundamental
  blockers early. Do not spend the entire effort polishing a static viewer.

PS4 graphics candidates remain the native stack documented in
`docs/INVESTIGATION.md`. On this run OpenOrbis headers at
`/opt/openorbis/OpenOrbis/PS4Toolchain` were verified. The existing Doom3 native
stack README and SeriousSam toolchain were read as references. No sibling code
or binary was copied into this repository; no graphics backend has been linked.
