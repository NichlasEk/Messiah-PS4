# Assigned mission: playable Messiah on PS4

Resumed at the user's explicit request on 2026-11-11. Retain the objective and
acceptance gates below.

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

## Current evidence and immediate sequence (2026-11-10)

The native PS4 SELF now renders textured City1 and animated Bob, sharing
prototype movement, scene collision, jump and posed-camera framing with the
controllable Linux PC prototype. Deterministic 360-tick PC/shadPS4 runs agree
on endpoint and counters. Native ScePad mappings have synthetic/virtual tests;
physical controller and console verification remain separate gates.

The first shared audio implementation reads the original effect/speech
archives and plays ambience, footsteps, wing and landing sounds on SDL and
SceAudioOut. All1,582 WAVs match an independent decoder; recorded PC and shadPS4
output confirms signal delivery. See `AUDIO.md`. Original sample IDs, VM
decoding/dispatch and variant selection are now implemented. Music, full sound
manager ownership, script/action scheduling and spatial audio remain incomplete.

The recovered native runtime already includes substantial oracle-tested VM,
actor, action, collision, camera, trigger and scene components. These are not
yet all connected to the prototype frame loop. Use the end of `HANDOFF.md` and
`SCRIPT-RUNTIME.md` for actual service coverage; diagnostic tests are not a
complete playable opening segment.

Continue toward the opening-segment gate in this order:

1. VM sound callbacks now connect to the bounded playback bank, with actor/
   position ownership, native removal cleanup and verified volume/stop/query
   controls. Negative delay/resource admission is now connected with snapshot
   comparisons; original retirement frame timing remains unverified. Complete
   actor/action/scene scheduling, then music and spatialization. Attached audio
   uses world-owned speech state; its verified linked-actor countdown stage is
   explicit. Trace actual possession44cb/4479b0; earlier43c4fd speech-copy lead
   was a particle routine, not actor/possession evidence (see AUDIO.md).
2. Connect the recovered world/script/action/physics services to one owned
   frame scheduler and renderer, retaining explicit failures for missing
   services. Replace prototype mappings only with verified original behavior.
   Actor attachment4479b0 and active-list removal now have a native world adapter
   using explicit ordered lists. Bound model poses can now be evaluated and
   skinned from the live source transform without ticking actor/blend clocks.
   Player release449c70, attachment/render frame scheduling and possession's
   body/camera/action transitions remain separate missing stages.
3. Populate and activate the opening scenes with their actors/triggers;
   implement possession, required AI/combat and progression, then save/load.
4. Package and validate the exact executable on physical PS4, preserving the
   tested artifact/hash. Broaden campaign/stability checks after the opening.

Original assets stay local and external to public source. Keep host tests,
shadPS4 execution, packaging/delivery and physical-console evidence distinct.
