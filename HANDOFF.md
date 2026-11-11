# Messiah-PS4 handoff

Full-port assignment accepted 2026-11-09; see `docs/MISSION.md`.
Resumed at user request 2026-11-11; use the latest checkpoint at the end.
Current checkpoint (2026-11-10): native PS4 SELF with textured City1, animated Bob
and prototype movement/collision/camera passes shadPS4. No PKG or physical PS4
validation yet. This file is chronological; use the latest sections at the end.

- Separate repository; parent and sibling worktrees left unchanged.
- `tools/inventory.py` inventories local data without execution or extraction.
- `docs/INVESTIGATION.md` records source leads, graphics candidates and gates.
- User supplied `media/setup_messiah.exe`; Inno Setup 5.2.3 extraction completed
  successfully into `media/extracted/` without running the installer.
- Game root: `media/extracted/app`; inventory: `artifacts/inventory.json`;
  original installer SHA-256: `artifacts/installer.sha256`. All remain local.
- IDX/DTA and SCN readers now validate all supplied files; see `docs/FORMATS.md`.
- Local evidence: `artifacts/formats.json`, `artifacts/pe-imports.txt`.
- Forty-one synthetic Python tests pass. All 122 TGA images decode with local Pillow.
- 3DX local-space geometry reader and PC preview/OBJ exporter implemented.
  All 319 files pass structural checks; see `docs/3DX.md`.
- Preview: `artifacts/duct03x.png`; mesh: `artifacts/duct03x.obj`.
  Corpus evidence: `artifacts/3dx-validation.json`.
- Initial transforms, UVs and embedded 8-bit textures implemented; see
  `docs/TEXTURED-SETS.md`. All 319 files parse to EOF with valid material refs.
- Large textured preview: `artifacts/acs02-set/preview.png` (two external
  placeholders); simpler full embedded case: `artifacts/acs08-set-v2/preview.png`.
- `tools/view_set.py` exports OBJ/MTL/PNG; derived assets remain local.
- Interactive SDL2/OpenGL PC viewer implemented; see `docs/INTERACTIVE-VIEWER.md`.
  Bounded Xvfb/llvmpipe test rendered 30 frames and verified injected orbit/zoom.
  Evidence: `artifacts/interactive-input-verified.png` and matching JSON.
- Original reached its main menu in Wine using a separate game copy and prefix
  under `artifacts/original-probe/`; all temporary test processes were stopped.
  Evidence: `screen-after-launch.png`, `status-after-launch.json` in that folder.
  This proves menu startup only, not gameplay or visual parity.
- User confirmed the interactive viewer works on the desktop (2026-11-09).
- STM reader decodes all 26,485 frames in 67 files; all 112 external references
  resolve with matching dimensions. Viewer/exporter now render a selected static
  frame; Acs02 has zero placeholders. See `docs/STM.md`.
- Opt-in diagnostic STM playback implemented with pause/step; 450-step GL test
  verified both sequence wraps and byte-for-byte texture readback.
  Evidence: `artifacts/animation-test.json`, `docs/TEXTURE-PLAYBACK.md`.
  RTX 4090 real-time test also passed texture readback; 180 frames, 47 texture
  advances in about 3 seconds (`artifacts/animation-desktop.json`). Window closed.
- Static inspection found shared STM callback 0x4c0e70 and a 16.16-style frame
  accumulator. Global 0x4fd94c time units remain unknown; no original FPS claim.
- Next: trace that global's writer/units and actual material blend state; capture
  original gameplay and compare camera/up axis, UVs, timing and transparency. No PS4 integration yet.
  DCR actors, animation payloads, script VM and original animation scheduling remain undecoded.
- Keep original assets/scripts/executables local. Stage explicit project files.
- Use the public ScummVM checkout as a reference, not its private history.
- No console connection or package installation was attempted.

- Native C99 STM library and CMake host/OpenOrbis builds added (`docs/NATIVE.md`).
  Sanitized host synthetic test passes. Native asset archive cross-compiles.
- Native 3DX geometry/resource reader and standalone C SDL/OpenGL host viewer
  implemented. All 319 files match Python geometry/resources/world transforms;
  all also pass native accessor traversal under ASan/UBSan. See `docs/NATIVE.md`.
- Static native Acs02 screenshot exactly matches Python (zero differing pixels).
  Native animated runs pass texture readback on llvmpipe and RTX 4090.
  Host executable: `build/viewer-host/messiah_viewer`; no Python runtime needed.
- Next implementation: quantify script/character runtime needs; resolve world
  placement and choose/link a PS4 renderer backend. No console executable yet.
- Full native/Python STM comparison passed: 67 files / 26,485 identical frames
  (`artifacts/native-stm-comparison.json`).
- CMP structural reader consumes all 6,572,584 bytes: 84,276 command nodes and
  79,822 arguments. No execution or opcode semantics yet. See `docs/SCRIPT-RUNTIME.md`.
- Source inventory: 128 files, 107 possible entry-closure files, 271 distinct
  call-shaped names; includes resolve. Conditional compilation is not evaluated.
- Next runtime step: map original dispatch/relocation to a small deterministic
  program and implement its host execution. Do not infer VM semantics from counts.
- Additional isolated Wine probes did not verify gameplay. Startup dialogs vary;
  inspect captures before input. Black frames/EGL errors remain unresolved.
  All temporary probe processes were stopped.
- Command structural links now implemented in native C99 and Python. Original
  x86 routine isolated in Unicorn agrees for all 252,828 links / 84,276 nodes /
  642 programs (`artifacts/cmp-link-oracle.json`). Three native ASan/UBSan tests
  and OpenOrbis archive build pass. This is not script execution.
- Next: identify command dispatch/opcode meanings and argument relocation;
  integrate native CMP loading only once a minimal program can execute faithfully.
- Native scalar predicate codes 1–6 implemented with original x87 unordered
  behavior. All 7,350 original-x86/native comparisons pass, including special
  floats and random bit patterns (`artifacts/scalar-condition-oracle.json`).
- Runtime operation dispatcher identified at 0x451270; type 4 has a second
  0–248 dispatch. INITACTOR=2, SPAWNPARTICLE=29, CALLSUB=32 have compiler
  evidence. See `docs/SCRIPT-RUNTIME.md` for exact evidence and next targets:
  condition chain around 0x46161a and scalar operand resolver 0x44d990.
- Native scalar operand resolver implemented: immediate/local/global values,
  optional call-parameter redirects, exact int32 results and bounded failures.
  All 16,384 native/original-x86 comparisons pass
  (`artifacts/scalar-resolver-oracle.json`), as do native sanitizers and PS4
  archive compilation. No actual program execution yet.
- Next: connect the condition-chain semantics around 0x46161a to these scalar
  primitives and reconstructed links; decode command operands without assuming
  that every command word +8 is an engine opcode.
- Native callback-driven command traversal now matches original 0x461460:
  150 synthetic programs / 7,009 nodes / 1,591 compared condition/action events,
  including returned position and final value (`artifacts/program-flow-oracle.json`).
  Engine actions are trace stubs in this verification, not gameplay services.
- Native sanitizer tests and OpenOrbis archive build pass for traversal. Next
  implement real operation dispatch and original command operand evaluation;
  native CMP program loading still required for running supplied scripts.
- Full native CMP scanner added with borrowed program/command/operation spans.
  All 164,740 events match Python exactly: 642 programs / 84,276 commands /
  79,822 operations (`artifacts/native-cmp-comparison.json`). Full local CMP
  passes native ASan/UBSan; four native and 41 Python tests pass. PS4 archive
  cross-build passes. No original program executed yet.
- Next assemble runtime command arrays and operation descriptors from native
  scan events; implement required condition queries/operation services before
  claiming an executable original script. Original files remain local.
- Native program construction implemented: all 642 original programs load into
  caller-owned records, links and operation descriptors under ASan/UBSan.
  Expanded `artifacts/native-cmp-comparison.json` verifies every command byte,
  operation mapping and link against Python. Four native tests and PS4 archive
  build pass. A synthetic serialized program executes through a trace action.
- Next: implement actual scalar operation services and remaining operand
  evaluation using the loaded descriptors. Original gameplay scripts have not
  been executed. CMP payloads remain borrowed and unchanged.
- Type-17 scalar assignment/add/subtract/multiply/divide now implemented in C.
  10,320 original-handler/native comparisons pass. Six signaling-NaN assignment
  results require a documented Unicorn quiet-bit correction, independently
  verified on physical host x87 in native tests. See `docs/SCRIPT-RUNTIME.md`.
- Static CMP inventory finds 10,486 occurrences of these subcodes, not proven
  runtime coverage. Next connect real operation execution to loaded programs,
  establish variable scope construction and complete command operand queries.
- Integrated `messiah_run_scalar` connects loaded programs to real variable
  predicates and scalar operations, with explicit unsupported-operation stops,
  operation budgets and fault indices. Five native sanitizer tests pass.
- Complete original/native execution comparison passes for 90 serialized
  synthetic programs, with no engine stubs (`artifacts/scalar-runtime-oracle.json`).
  Both variable tables and return states match. PS4 archive builds.
- First original candidate: ordinal 266, offset 5,008,817, three commands/two
  operations. Static filter finds only implemented scalar shapes. Next identify
  its owning actor/variable table and compare execution with original routines;
  it has not yet been run. Candidate inventory is local in
  `artifacts/scalar-program-candidates.json`.
- First original CMP program now executes: ordinal 266, owned variable table
  at 5,008,809 (one type-4 entry). Native and original x86 match after each of
  100 invocations, 110 operations and 100 conditions; no operation stubs.
  Evidence `artifacts/original-scalar-program.json`; not gameplay/frame proof.
- Standalone native host artifact: `build/script-probe/messiah_script_probe`.
  Run `... media/extracted/app/Messiah.cmp 266 100`; no Python/Wine needed.
  Original data remains unchanged; scope tables are copied.
- Program 0 stops at command 1 / operation 0, type 4 with u32 +4 = 30,
  file offset 841,208. Next trace that case in dispatcher table 0x80aae0 and
  implement its actual semantics; do not silently skip unsupported operations.
- Native metadata API and all 642 program loads pass ASan/UBSan, five native
  tests pass, and OpenOrbis archive cross-build passes. Probe is host-only.
- Call 30 identified as ModelAmbient using local Defines.h and original table.
  Native RGB-state update and explicit-model runtime dispatch implemented;
  2,056 direct original/native comparisons pass (`artifacts/model-ambient-oracle.json`).
  Renderer is not connected. Probe uses explicit diagnostic initial RGB 1,1,1.
- Program 0 now executes its ModelAmbient operation, then stops at command 2 /
  operation 1: CallSub type 32, identifier 2134, file offset 841,272. Source
  bird.hxx suggests BackGroundTriggerChecks; next verify ID lookup and scope/
  parameter binding. No operation is silently skipped.
- Five sanitizer tests, original program-266 regression and PS4 archive build
  pass. Shared runtime bridge now requires `native/src/model.c` as well.
- Native CallSub ID lookup, cached host callee loading and bounded nested
  execution implemented. Thirty-one original/native cases verify real lazy
  lookup, parameter binding/restoration and scalar callees (`artifacts/callsub-oracle.json`).
  Missing calls/depth exhaustion stop explicitly; earlier writes remain.
- Program 0 now enters ID 2134 / ordinal 637. Nested failure: command 1 /
  operation 0, offset 6,451,890, type 17 subcode 9 (_seti), query ID 18 VColAngle.
  Source CharMain.hxx:1734 confirms BackGroundTriggerChecks. Next trace query
  dispatcher 0x44e1f0 and actual collision-state source; no constant fallback.
- Five sanitizer tests, 100-invocation program-266 probe and PS4 archive build
  pass. Nested faults now print their callee ID and local command/operation.
- Explicit collision-state query API implemented for VColAngle (18),
  VColAngleFace (44) and masked VColMaterialProperties (26). All 3,060
  original/native getter comparisons pass on synthetic actor snapshots.
  State validity is mandatory; no invented zero collision result.
- Runtime _seti and integer engine-query conditions now use an explicit query
  service. Native integration tests pass. Host probe still stops on query 18
  because it has no actor simulation, and now says so directly.
- Next collision producer targets: angle stores 0x461fcd and 0x46206d, helper
  0x44df80 and vector normalization 0x420090; material writes 0x461dc8/0x4628e3.
  Angle units, collision solver and actor/world initialization remain unverified.
- Five sanitizer tests, CallSub/original-program regressions and PS4 archive
  build pass. New standalone getter bridge: `native/src/collision.c`.
- Contact-vector normalization and signed supplemental-angle math implemented
  in `collision_math.c`; explicit-vector wrapper sets only angle validity bits.
  Original helper comparisons: 2,010 normalization + 4,120 angles + 2,010
  composed updates pass. Normalized float bytes and integer angles match;
  maximum double angle difference 4.55e-13. No full collision-solver proof.
- Units are approximately 4096/turn, parallel +2048, opposite 0; see
  `docs/SCRIPT-RUNTIME.md` for original actor/global vector sources and zero
  vector behavior. Six sanitizer tests and PS4 static archive build pass.
  Math now needs libm; PS4 executable linkage remains unverified.
- Next trace actual contact generation/material producer and actor/world
  initialization. Host probe intentionally still has no collision service;
  do not attach synthetic vectors or invented no-contact zeros as gameplay.
- Original sphere-tree broad phase and 3DX tree decoder implemented. Tree
  block starts at geometry_end + header u32(+40), size header u32(+44).
  Original loader 0x41dd80/relocator 0x41dd40; traversal 0x428ca0.
- All 319 real files pass: 13,878 trees, 532,176 nodes, 273,027 leaves;
  native covering-sphere queries preserve every tree's exact leaf order.
  Original x86 comparison passes 1,036 synthetic queries / 1,398 candidates.
  Evidence artifacts/collision-tree-{oracle,corpus}.json; docs/COLLISION.md.
- Six sanitizer tests and OpenOrbis archive build pass. No contacts/gameplay
  yet. Next resolve leaf-to-polygon selection inside 0x428d40 and contact
  paths 0x4279f0/0x428140/0x428260. Material accumulator producer traced to
  0x42a270; details and original offsets in docs/COLLISION.md.
- Connected 3DX view to collision trees and local polygon inputs with
  messiah_3dx_collision_tree / messiah_3dx_collision_polygon (no struct ABI change).
  Original leaf map: triangle IDs first, quad IDs after triangle count;
  normals triangle+43 / quad+56, material refs triangle+39 / quad+52.
- All real leaves validated: 13,559 scene object IDs and 259,468 polygons
  (190,341 triangles + 69,127 quads), vertices/normals/materials match Python.
  artifacts/collision-polygon-corpus.json; tool check_collision_polygons.py.
  Six sanitizer tests, all 319-file native accessor runs and PS4 archive pass.
- Next: collision-specific transforms 0x467080/0x467020 and actual contact
  test 0x428140 -> 0x427b90, plus alternate 0x4279f0/0x428260 paths.
  Candidate geometry is now available; intersection/response is not implemented.
- Implemented one-sided original plane gate 0x428140, preserving x87/double/
  float staging and start-inclusive/end-strict threshold behavior.
  11,048 original/native cases pass, 2,149 with exact forwarded float bytes;
  oracle stops before 0x427b90 containment. artifacts/collision-plane-oracle.json.
- Six sanitizer tests and PS4 archive pass. Nonfinite/output-overflow failures
  preserve output. This is an infinite-plane gate, not a full polygon hit.
- Next 0x427b90 computes bounded fraction, scaled candidate point (stack+0x10
  at 0x427c72), then polygon basis/containment via 0x420040/0x420150/0x4279b0.
  Details in docs/COLLISION.md. Actor integration and PS4 executable still absent.
- Implemented original 0x427b90 prefix to 0x427c72 as
  messiah_collision_candidate: bounded fraction and twice-rounded contact point.
  10,030 original/native cases pass; 4,890 candidates have exact double fraction
  and float point bytes. Oracle stops before containment, not a full hit claim.
  artifacts/collision-candidate-oracle.json; tools/check_collision_candidate.py.
- Six native sanitizer tests and PS4 archive compilation pass. Next original
  polygon basis/containment after 0x427c72; no actor/world integration yet.
- Implemented original face basis/projection/edge containment in
  messiah_collision_contains. Original tolerance is float -0.09, winding and
  degenerate behavior preserved. Triangles/quads supported; output unchanged
  on rejection/invalid input. No actor/global writeback yet.
- Entire original 0x427b90 runs without hooks for 4,196 synthetic face tests;
  408 accepted, predicate and stored float edge values match native results.
  artifacts/collision-contains-oracle.json; tools/check_collision_contains.py.
  Six sanitizer tests and PS4 archive build pass.
- Next compose gate/candidate/containment with explicit contact state and
  verify moving-sphere face hits, then transformed real scenes. Original state
  write offsets and remaining edge/vertex path 0x428260 in docs/COLLISION.md.
- Composed original moving face path in collision_face.c with explicit sweep
  and contact state. Original upper bound/marker/normal, 68-byte metadata,
  corner count, edge values and conditional special-object update preserved.
  Triangle hits preserve prior fourth edge; no original pointers imported.
- Full original 0x428140 -> 0x427b90 oracle (no hooks): 4,000 cases, 656 hits
  (202 triangle/454 quad), query/contact bytes match. Evidence
  artifacts/collision-face-oracle.json; tools/check_collision_face.py.
- Six sanitizer tests incl closest-hit sequence pass; PS4 archive builds.
  Next collision transforms/runtime metadata for real 3DX face queries, then
  edge/vertex contact 0x428260 and response loop. Still no playable executable.
- Added verified original vector/point affine transforms and
  messiah_3dx_collision_prepare using serialized initial object flags/pose.
  4,000 x86 transform comparisons pass; 25,257 first/last real polygon samples
  across 319 files pass; all 259,468 polygons prepare under ASan/UBSan.
  artifacts/collision-transforms-oracle.json. Translation-only objects 10,639;
  affine objects 2,920. Initial pose only, not runtime animation/movement.
- MessiahMesh appends object_offset (ABI size changed). ctypes native_assets.py
  and native host viewer rebuilt; full 319-file geometry/resource regression
  passes. Six sanitizer tests and PS4 archive build pass.
- Next runtime polygon metadata and face sweeps on real prepared polygons,
  preserving candidate/material filters. Edge/vertex path and actor response
  remain. No playable executable or PKG yet.
- Added messiah_scene_face (messiah_scene_collision.h): native view/mesh/leaf
  to prepared initial-pose geometry, deterministic runtime metadata and face
  contact state. Triangles preserve defined original fields and zero unknown
  stack bytes; quads retain raw metadata. No guessed material filtering.
- Direct native entry point vs full original face routines: 50,514 cases on
  25,257 original polygons across 319 files, all state/results match; 25,154
  hits. artifacts/scene-face-oracle.json; tools/check_scene_faces.py.
- All 259,468 real polygons traverse native scene-face path under sanitizers;
  six native tests, 4,000 synthetic original regressions and PS4 archive pass.
- Next material lookup/filter 0x428d40 and candidate traversal integration,
  then edge/vertex contacts 0x428260 and actor response. Still no playable PKG.
- Resolved material properties: source 56-byte texture u16+30 -> runtime
  50-byte material u16+40 (0x471992). Runtime lookup 0x4895d0 indexes global
  table; local texture IDs are remapped during scene registration.
- Added properties to native/Python texture descriptors (Texture ABI changed,
  bridge/viewer rebuilt), verified predicate and initial-scene filtered face
  entry messiah_scene_material_face. Bit2 skips only for query-kind0/mode0.
- Original oracle: 1,005 property-copy +9,045 real-lookup/filter cases pass.
  artifacts/collision-material-oracle.json. All 319 native/Python assets match;
  8,330 descriptors, 121 bit2-set. Six sanitizer/41 Python tests and PS4 archive
  build pass. Runtime property mutation/name remapping remains unimplemented.
- Next candidate traversal + filtered initial-scene face queries, then runtime
  materials and edge/vertex contact/response. No playable PKG yet.
- Added messiah_scene_object_faces: serialized object tree -> bounded original
  candidate order -> initial material filter -> closest face hit. Explicit local
  sphere/world sweep and caller workspace; errors discard tentative state.
- Real-data integration comparison passes 27,118 queries / 13,559 objects /
  319 files: 311,008 candidates, 2,646 filtered, 26,420 queries with hits.
  artifacts/scene-object-faces.json, tools/check_scene_object_faces.py.
  Reference uses independent serialized-tree traversal/filter plus previously
  verified native leaf tests; not an end-to-end original-world comparison.
- Six sanitizer tests and PS4 archive pass. Next original covering-sphere
  construction and scene object selection, then edge/vertex contacts and actor
  response. Object-local sphere remains explicit, no inverse transform guessed.
- Added messiah_collision_motion_sphere from original response-loop block:
  center=start+direction*(scale/2), radius=body_radius+scale/2, original x87
  rounding retained. No endpoint averaging or guessed direction normalization.
- Original block vs native output bytes: 5,003 cases pass, evidence
  artifacts/collision-motion-sphere-oracle.json. Six sanitizer tests and PS4
  archive build pass. Original checker uses strict 100-instruction bound.
- Scene dispatch 0x429760 consumes tree candidates BACKWARDS, skips object
  flags&0x4200, calls 0x428d40; static evidence, not yet oracle-tested.
  Next scene selection + world-to-object sphere conversion and composition;
  edge/vertex contacts/actor response still missing. No playable PKG.
- Implemented messiah_3dx_collision_local_sphere: original float-stored
  world-center minus object position; translation-only or transposed matrix
  0x4204b0 path, radius unchanged. Initial serialized pose only.
- Full original conversion block vs native: 27,118 queries / all 13,559 objects
  /319 files, all 16 output bytes match. 10,639 translation and 2,920 matrix
  objects. artifacts/collision-local-sphere-oracle.json; checker executes real
  0x4204b0, no arithmetic hooks. Six sanitizer tests and PS4 archive pass.
- Next integrate scene tree candidates in REVERSE order, flags&0x4200 skip,
  world-to-local sphere and existing object faces. Then edge/vertex path and
  actor response. Moving poses not yet represented; no playable PKG.
- Added messiah_scene_faces: world sphere -> scene tree -> reversed object
  candidates -> flags&0x4200 exclusion -> local sphere -> filtered object faces.
  Two disjoint caller workspaces; mesh+1 contact tokens; atomic state update;
  explicit per-traversal/per-object budgets and whole-scene object limit.
- All 319-file integration passes: 1,270 queries, 1,174 hits, 31,198 object
  candidates, 4,907 excluded. artifacts/scene-faces-integration.json. Reference
  independently traverses scene tree/filters/dispatches; native verified object
  routines provide narrow-phase reference. Not original world-response proof.
- Six sanitizer tests and PS4 archive pass. Next original dispatch comparison
  and edge/vertex contact 0x428260, then actual response/actor integration.
  Scene query only tests faces in initial poses; no playable PKG yet.
- New original edge/vertex probe tools/probe_collision_edges.py executes full
  0x428260 (unmodified helpers), 11 synthetic fixtures; analytic hit times and
  state contract pass. artifacts/collision-edges-probe.json remains local.
- Critical evidence: both branches ignore query lower bound in fixtures; vertex
  normal uses GLOBAL 0x5b1968 scale, edge normal uses query+0x38. Mismatched
  scales change vertex normal only. Vertex special-object write is conditional;
  edge fixture leaves it unchanged. Face metadata/object remain untouched.
- Native edge/vertex code not implemented yet. Next translate 0x4283b0 vertex
  roots and 0x4286c3 edge projection/roots with explicit response-loop scale;
  extend probe into differential comparison. Do not reuse face lower-bound
  predicate or assume both branches have identical contact/global writes.
- Added messiah_collision_vertex_time: original stored-double a/b/discriminant
  -> extended roots -> exact root selection/upper bound. No face lower bound.
  Atomic output, explicit invalid/degenerate input handling.
- Original root-block comparison: 10,009 cases, 1,102 hits, selected double bytes
  exact. artifacts/collision-vertex-time-oracle.json. Includes underflow case:
  positive extended root rounds to double zero, sentinel1 accepted if upper>1.
- Six sanitizer tests/PS4 archive pass. Full vertex contact not yet complete:
  next original coefficient generation 0x4283b0 plus broad phase/normal writes,
  then edge projection/root path. Existing scene API still face-only.
- Implemented messiah_collision_vertex: full single-vertex broad phase,
  original mixed-precision coefficients/root selection and normal/state writes.
  Explicit response-loop scale; positive body radius; atomic miss/error states.
- First-vertex original branch vs native: 6,000 cases /1,953 hits pass with exact
  fraction/marker/normal/special bytes, including translated world vertices and
  mismatched global scale. artifacts/collision-vertex-oracle.json. Extended
  probe still passes its 11 full edge/vertex cases. Six sanitizer tests/PS4
  archive pass. Coefficients documented in docs/COLLISION.md.
- Next edge projection/root path 0x4286c3; then interleave vertices/edges in
  original polygon order and integrate scene. Current scene queries face-only.
- Added messiah_collision_edge_project/MessiahCollisionEdgeProjection: original
  float relative endpoints, normalize edge with double length, cross/normal/edge
  basis and projected endpoints. Zero edge preserved, no invented axis.
- Full original preparation including real helpers matches all output bytes in
  6,000 cases, 300 zero edges. artifacts/collision-edge-projection-oracle.json.
  Six sanitizer tests and PS4 archive pass.
- Next 0x428817 onward: perpendicular motion normalize, roots/query-scale and
  along-edge interpolation bounds, then contact normal. Edge contact itself
  remains incomplete; scene queries still face-only, no playable PKG.
- Added messiah_collision_edge: full projection, perpendicular motion/root
  arithmetic, segment bounds and normalized world contact normal. Updates only
  sweep fraction/marker/normal; positive scale/radius; atomic error/miss.
- Complete original first-edge branch vs native: 6,000 cases/560 hits, full
  mapped query bytes match. artifacts/collision-edge-oracle.json. Six sanitizer
  tests and PS4 archive pass. Root/float-store details in docs/COLLISION.md.
- Next interleave vertex/edge in original triangle/quad order; compare complete
  0x428260, then caller face/boundary gating and scene integration. Current scene
  API remains face-only and no playable PKG exists.
- Added messiah_collision_boundary, interleaving vertex i then following edge
  with shared closest-hit state and atomic error rollback for triangles/quads.
- Full original 0x428260 comparison: 4,000 cases/1,186 hits, 241 multiple-update
  cases; exact mapped query/contact bytes. artifacts/collision-boundary-oracle.json.
  Six sanitizer tests, original 11-fixture probe and PS4 archive pass.
- Caller evidence 0x42965b: face first, then boundary if frame+10c mode!=0 even
  after face hit. Any hit writes query+5c material, +94 object, +98 owner/context;
  distinct from face-global metadata! Next explicit native association record,
  caller oracle and integration. Alternate BH path 0x4279f0 still unimplemented.
  Scene query API currently face-only; no playable PKG/console validation.
- Added MessiahCollisionAssociation and messiah_collision_polygon_contact:
  face then optional boundary, shared closest hit, material/object/owner tokens
  updated on either hit, all three states atomic on errors/misses.
- Actual original caller 0x42965b..429755 (real face/boundary/material lookup)
  vs native: 4,000 cases /1,217 hits, 656 face-final and561 boundary-final;
  mapped 256-byte query and96-byte contact globals match. Evidence
  artifacts/collision-polygon-contact-oracle.json. Six sanitizer tests/PS4 archive pass.
- Next initial-scene polygon/material association wiring and combined contacts
  through bounded object/scene paths. Existing scene API still face-only;
  alternate line query and actual actor response not yet implemented.
- Added MessiahSceneContactQuery, messiah_scene_polygon_contact and
  messiah_scene_contacts. Combined face/boundary caller now runs through bounded
  scene/object candidates, initial materials, local spheres and original order.
  Associations: material local index+1, object mesh+1, owner caller token.
  Three states atomic; shared traversal retains old face-only APIs.
- Independent serialized-tree/filter/metadata integration on all 319 files:
  centroid 2,508 queries/2,372 hits (2 boundary-final); edge targets 2,508 queries/
  2,374 hits (26 boundary-final). Evidence scene-contacts-integration.json and
  scene-contacts-edges-integration.json. Generic verified native polygon caller
  is reference narrow phase; not original full scene/response proof.
- Face-only 1,270-query regression, six sanitizer tests and PS4 archive pass.
  Next original response loop consuming contacts, runtime associations/moving
  poses and actual actor movement. Contacts alone are not playable movement.
- Added messiah_collision_response_step: original no-auxiliary-record branch,
  contact flags, one-unit advance margin, projected remaining direction, 1.01
  normal offset, normalized new direction/scale and last-iteration stop.
- Actual original response block 42a73a..42a948 +4200d0 vs native: 6,000 cases,
  5,142 responses/1,285 last-iteration, exact movement/flag bytes. Evidence
  artifacts/collision-response-oracle.json. Six sanitizer tests/PS4 archive pass.
- Next repeated scene-query loop with original initial direction setup,
  termination/zero-length and contact/material accumulation. Auxiliary motion
  record branch and actual actor integration remain. No playable PKG yet.
- Added collision_move.c: original no-aux/cache/dynamic-prepass movement loop,
  direction init/zero-motion, world sphere/query/response iterations, material
  accumulation, original exhaustion, atomic output on callback errors.
- Complete original42a270 with explicitly scripted scene-query replacement vs
  native: 1,000 cases/1,950 queries/50zero motions match query sequence bytes,
  final positions, flags/materialbits/counters. artifacts/collision-move-oracle.json.
- Added messiah_scene_move adapter and config for initial-scene movement.
  All319 files/1,270 forward-reverse motions pass independently wired callback
  integration:1,890queries/636contacts/635adjusted positions. Evidence
  artifacts/scene-movement-integration.json. Six sanitizer tests and PS4 archive pass.
- Important exhaustion: with initial limit>1, even a final-query miss returns
  adjusted start; earlier misses return target. Verified and unit-tested.
- Next observable host movement harness + inspect actor callers' auxiliary-state
  needs, actual actor init/script query/animation. No playable game/PKG/console
  verification yet; full original scene queries not oracle-tested end-to-end.
- Native host viewer now has C collision-probe mode: bounded automatic test
  position selection, radius2 sphere, WASD/QE movement through scene_move, R
  reset, orbit/zoom, visible requested/actual path. No gravity/actor gameplay.
- --collision-demo with finite frame limit/capture executes one known crossing.
  Acs02 demo:1contact/2queries, adjusted endpoint, llvmpipe readback PASS;
  artifacts/collision-probe-1.png visually inspected. Overlay intentionally
  draws through geometry. docs/NATIVE.md includes exact controls/commands.
- Isolated Xvfb/XTest C/W/R/C/Escape test:109motions,316frames,readback PASS;
  those key-driven motions were contact-free. Demo proves a contact separately.
  Normal viewer capture byte-identical to old native-c-static.ppm. No sessions
  left running. Viewer rebuilt; runtime/PS4 library unchanged this turn.
- Next inspect actor callers/auxiliary-state requirements and connect actual
  actor initialization/script queries/animation; diagnostic sphere is not player
  gameplay and no playable PS4 executable/PKG/physical test exists.

- Actor callers confirmed both radius-zero/mode-zero wrapper42b0d0 and direct
  radius-at-actor+19c/mode-one calls, with auxiliary4float record,2iterations.
- Added MessiahCollisionMotion and response_motion/move_motion variants; exact
  auxiliary scaled projection and persistent double scratch, atomic rollback;
  no-aux APIs remain wrappers. Scene adapter still uses no-aux variant.
- Aux oracles:6000single responses and1000movement calls/1950queries pass exact
  bytes; no-aux regressions pass. artifacts/collision-{response,move}-aux-oracle.json.
  Six sanitizer tests, viewer build, PS4 static archive pass. No executable/PKG.
- Next radius-zero query path and initial-direction record, then actor setup/
  scene auxiliary integration. Auxiliary is not yet connected to actual actors.

- Radius-zero movement now supported and checked against original:4000point
  polygon cases/577hits and1000aux point moves/1950queries. Separate alternate
  line-query flag is not radius zero and remains unsupported.
- messiah_scene_move_motion integrates auxiliary state with scene contacts;
  rejects radius0+boundarymode nonzero up front. Point/aux and sphere/aux tests
  each cover319files/1270motions. Point1870queries616contacts; sphere1889/635.
  artifacts/{collision-point-contact-oracle,collision-move-point-aux-oracle,
  scene-movement-point-aux-integration,scene-movement-aux-integration}.json.
- Six sanitizer tests, viewer and PS4 static archive pass. Actual actor system
  not yet wired. Next optional initial direction/scale record at core42a270arg6
  (copied directly at42a413..42a42e), then actor initialization/motion/queries.

- Added MessiahCollisionDirection and move_prepared/scene_move_prepared APIs:
  optional original4float direction/scale copied verbatim, scale0returnsstart,
  no recomputation fromend. Existing wrappers retain prior behavior.
- Prepared full-loop oracle:1000cases1884queries59zero-scale returns each for
  sphere/noaux andpoint/aux. artifacts/collision-move-prepared{-point}-oracle.json.
  Automatic-direction aux regression and6sanitizer tests pass; viewer/PS4archive
  builds pass. Still no PS4 executable/PKG/console gameplay.
- Next actor initialization/CMP descriptor semantics. Source app/char.spt includes
  MessiahScripts/CharMain.hxx; Bob1 in bob5.hxx uses bobHeader,BobIdle,BobGen.hxx.
  CMP section5 actor28-byte records, section3 header542-byte records. Need actual
  runtime constructor and compiled mapping, not guessed source ordinal.

- Added messiah_cmp_find_actor: full-file validated signed actor ID lookup,
  unsigned header ID selection, descriptor/header offsets, program ordinal,
  header payload size/raw+8/+10 fields. Atomic missing/malformed errors.
- Actual original440650/440610 list lookups match275queries:267actor IDs plus
  boundaries;138resolve bothactor/header. Bob1439=>program83/header157,+8=1,
  +10=534 (sourceBobIdle). artifacts/cmp-actor-lookup-oracle.json.
- Constructor4450e0 lookup, cachedheaderfallback445cba, allocation/zero0x274at
  4452aa; ID->actor17e. variables copy445713..445806 writesactor218. Need decode
  header consumedfields and complete actor/model/state construction next.
- Six sanitizer tests, viewer and PS4 static archive pass; no gameplay/PKG.

- New actor.c/actor.h: typed MessiahActorCore, header/CMP init APIs reproducing
  original442a00..442af5 incl442d2f unsigned type20 scale branch. Body/feet radius,
  fallback/offsets,flags,type,health,gravity,scale; unknownfield1bc/213/1c0 named
  byoffset. No full actor/model/AI/variable allocation yet. Atomic errors.
- Original prefix oracle165realheaders+2048syntheticcases exactfields PASS,
  artifacts/actor-core-oracle.json. Bob body40feet30offset10gravity-2terminal-20
  health6000scale1. Six sanitizer tests, viewer/PS4 static archive pass.
- Next descriptor initial state/program/rank and mutable variable instances
  (445713..445806), then model assets/fullspawn. Rest of442a00 AI services remain.

- Added MessiahActorVariables owned blob/capacity API inactor.c. Uses validated
  actorprogram ordinal; descriptor8bytes + independent12byte type2/5vectors;
  vector+4 stores bloboffset, never hostpointer. ScalarScope accepts table asis;
  bounded mutable vector accessor. No game vector operations implementedyet.
- Original445780..4457f8 constructorcopy with allocator-only replacement matches
  all267actors/2855variables/171vectors, artifacts/actor-variables-oracle.json.
  Synthetic independent instances/scalaradd/vectorwrites/truncation/overlap/
  capacity tests pass;6sanitizer tests,viewer/PS4archive build pass.
- Next combine core/descriptor/variables/program into actual actor instance and
  exercise Bobprogram83 with explicitservices; model/world/animation stillneeded.

- MessiahActorInstance/init combines definition/core/ownedlocals/modelambient,
  descriptorstate/action/rank. state+8,action+10,rank+12,field18e+13,flagsOR4;
  RGB1verified originalmodelallocation442588. No model/AI/world/actions attached.
- script_probe new --actor signed-id invocations. Bob1439=>program83state1action534
  rank8locals34 initialized, then first unsupportedoptype23flags137 atcommand1/
  operation0serialized4850199,0operationscompleted. artifacts/bob-actor-probe.log,
  exit1expected. SourceBobGen beginsPrint; next inspect actualtype23handler.
- Oldprogram266100invocations110operations regression passes. Sixsanitizertests,
  viewer/PS4archive build pass. No PS4executable/PKG/gameplay yet.

- Type23Print implemented via bounded decode+explicit sink inScriptCalls;
  suppress_print represents host-evaluated originaldebug actorfilter. Scalar
  signedint+4->float->resolver, text+optional%6.2f newline, -1sentinel checkedafter
  resolve. No sink=>fail. Hostwritesprefixliteral. Updatedctypescheck_callsub ABI.
- Original45fbb0/44d990 vsnative1000immediate/local/globalcases PASS, logger-only
  hook; artifacts/script-print-oracle.json. Filter/formatter notoracle-tested.
- Bob now printsHANGING0 thenCallSub2822/program386 (Sub_SqueezeCheck source),
  next query4mask256 unsupported,1operationcompleted. artifacts/bob-after-print.log.
  Next inspect originalquery4 and wire initializedactorstate, thencontinue.
- Sixsanitizertests,program266100invocations regression,viewer/PS4archivepass.

- messiah_actor_query now handles1,2,4,7,22,31,45,46,50,67 frominitializedfields.
  Added actor_flags runtime+188, initial0x2000000 from4452f0constructorprefix.
  Probecontext carries actualinstance; unknownqueries stillfail.
- Actual44e1f0 oracle10240comparisons10queries PASS; actor-query-oracle.json.
  Sixsanitizertests,scalar266regression,viewer/PS4archivebuild pass.
- BobcompletesPrint+CallSub2822(Sub_SqueezeCheck), nowquery59VActionList right1540,
  command4,2completedops. artifacts/bob-after-actor-queries.log expectedexit1.
  Nextaction/listrecords:44eaa2 resolvesrightoperand then440680 actionlookup;
  record+2==255 list, +28signed16IDs. Need actualcurrentaction/listsemantics.

- Action/list index + membership API added in cmp.c/h. Full-file validation,
  bounded members/terminators, atomic failures, one-level type255 expansion and
  class filtering; direct members signed16 vs unsigned current action. Outer
  first reference signed16, later references unsigned16 (original loop quirk).
- check_action_lists.py indexes all1165 records independently and runs actual
  44eb29 membership+440680 lookup. 29103 comparisons/7889 hits PASS; empty outer
  record762 excluded from comparison and safely rejected natively (original
  null dereference44eb38 in explicit snapshot). action-list-oracle.json local.
- Important constructor clarification from actual disassembly:440a70 returns
  the action record itself;4456e1 reads u16+0, NOT+6/child.4456e4->actor+182.
  Bob initial534 is current ID at that stage. Need AI class producer:actor+258
  pointer then+160, plus later constructoreffects before wiring query59.
- API remains separate; actor query59 still unsupported and Bobstop unchanged.
  No animation playback implemented by this step. Synthetic tests cover file
  truncation, optional/child payload indexing, class filtering, signed IDs,
  empty/missing/unterminated lists and unchanged outputs.
- Six ASan/UBSan tests pass; viewer and OpenOrbis static archive builds pass.
  No PS4 executable/PKG or physical-console verification from this step.

- Instance now has ai_class/current_action/has_ai; type&0x18AI branch,header+104
  classcopy. Query59 connected inprobe via explicitactor_action_query + cached
  actionindex, checksnonzero initialIDexists. No animation playback/resources.
  Service requiresAIfornonzeroquery; non-AIdirectactions stillunsupported there.
- Original442b51..442c5b including4b82f0 allocator-only oracle677cases165real+512
  syntheticPASS,469AI. Isolated4456d8IDcopy alsoverified. Evidence
  actor-action-state-oracle.json; actor-query-oracle10240regressionPASS.
- Bob current534,hasAI1,class0x00102010; query59 nowpasses. Newstopcommand13/op15,
  type50flags0,offset4851123,2opscompleted. bob-after-action-list.log exit1expected.
  NextActorFlag handler45cbc0: signedint+4->float->44d990 selector1, then u16+2
  mode8/36=>460ca0,38=>460c80. Currentmode38(_clr),mask08000000. Implementexact
  mutationservice andwire runtime; don't skip unsupportedoperations.
- Sixsanitizertests,scalar266100invocations,viewer/PS4archive builds pass.
  ctypesInstance updatedincheck_actor_queries.py. No PKG/physicalPS4test.

- Type50ActorFlag nowdecoded via signedint+4->float->scalarselector1 thenexact
  originaldoublebits/x86maskedshift conversion (safe unsignedC,includinglarge/
  nonfinite/highbitresults). Mutationactor+188:8/36OR,38AND~mask,othersno-op.
  ExplicitScriptCalls.actor_flag callback appended; probeactualmutableinstance;
  missingcallback/invalidoperandfail. check_callsub.py ctypesABIupdated.
- check_actor_flag.py original45cbc0->45ea56 resolver+mutation without hooks:
  5000cases PASS immediate/local/global/int/float/nonfinite/highbit/unknownmodes.
  artifacts/actor-flag-oracle.json. 31CallSuboraclecases andscalar266regressionpass.
- Bobadvances tocommand28/op32,type9flags0,offset4852195,4completedops;
  bob-after-actor-flag.log expectedexit1. NextDirectiontype9 handler459080;
  sameoperanddecode,mode8/36=>45f800,38=>45f7f0,42=>45f7d0,43=>45f7b0,44=>45f790.
  Actualopmode38,mask8000. Inspectfields/sideeffects,thenimplementexplicitservice.
- SixASan/UBSantests,viewer/PS4archivebuildspass. NoPS4executable/PKG/hardware.

- Type9Direction implemented with sharedverifiedflagoperandconversion and
  explicitScriptCalls.direction callback.8/36OR core.flags,38clear.42/43OR/clear
  explicitlinked_flags (actor+268 target+8);44OR linked intoownflags ignoringmask.
  Unknownmodesno-opafterresolve. Missinglinked42..44failsatomic; probeNULLuntil
  actualinputobjectexists. CallbackABIupdatedincheck_callsub.py.
- check_actor_flag.py --direction:actual459080+45f790..45f800,5000casesown/linked
  fieldsandoperandsPASS(nohooks). direction-oracle.json. ActorFlag5000regression,
  CallSub31,scalar266100invocations,sixsanitizertests,viewer/PS4archivePASS.
- Bobnow5completedops,query16VActiveTime failsatcommand29; bob-after-direction.log
  expectedexit1. Query44e387 readsactor+190. Nextinvestigateproducerbeforewiring:
  stores441d2e/44af77/44b0ae/4b8e18; counterneedsrealspawn/updateordering.
  NoPS4executable/PKG/physicalverification.

- active_time u32(+190) andfield214 u16 addedtoInstance,zeroonnewallocation;
  query16and52 supported. advance_counters primitive incrementsmod32/16bits;
  NOTautomaticallycalledbyprobe andNOTscheduler/physics/animationcompletion.
- Original44af11/44b048 script461460 precedes447db0/447870/4492d0 thenincrements
  44af55/44b08c; alternate462f70incrementstage. Newallocation4452bf..4452ca zero.
  Restore441d2b copies saved+1c.43e17b/4b8e18 areotherobjectcoordinatecontexts,
  doNOTinferactorresetfromraw+190matches.
- check_actor_counters.py6144comparisons3originalincrementblocks+newallocation
  zeroingPASS; queryoracleexpanded12queries12288comparisonsPASS;677actionstate
  ctorcasesPASS. Instancectypesupdated. Sixsanitizertests,scalar266regression,
  viewer/PS4archivebuildpass. NoPKG/executable/physicaltest.
- BobnowCallSub2585/program489 Sub_ChangeStateToNormal; nestedtype8flags0mode38
  mask200000 at6371950,callercommand29/op33,5completedops. Improvednestedfault
  logsprintactualoperationoffset. bob-after-active-time.logexpectedexit1.
  NextState/type8handler458f00 resetsfield214 beforeoperanddecode; followbranch
  mutationsandaddexplicitservice,thencontinueBob. Counter advancementnotwired.

- State/type8 implemented: sharedintegeroperanddecode; mode39hassecond+12
  selector4. ExplicitScriptCalls.state callback, actorstate mutation8replace/
  36OR/38clear/39clear-thenORsecond/44ORlinked. Everyvalidmodeevenunknownresets
  field214,active_timeunchanged. Missinglinked44fails; probenolinkyet.
- Nativeprevalidatesoperands/target atomically; original458f0e resetscounter
  beforedecode and39clearsbeforeseconddecode. Valid scalar operandsidentical;
  malformedinputfailswithoutoriginalpartialwrites/crash. Testscoverthisboundary.
- check_state.py6300original458f00->45ea56comparisonsnohooksPASS. ActorFlag5000,
  Direction5000,CallSub31regressionsPASS. Sixsanitizertests,scalar266100invocations,
  viewer/PS4staticarchivebuildPASS. ScriptCallsctypesABIupdated.
- Bobnow12completedops,Sub_ChangeStateToNormal2585=>Sub_SetCameraNormal2546/
  program503,firstoptype38flags0value100offset6382886. bob-after-state.logexit1.
  NextCameraGroundClearance handler45c0e0: signedint+4->float->44d990selector1,
  fstpfloat[global5ce300]+1c4. Determineactualglobalexecutiontargetbeforewiring,
  notautomaticallyscriptactor. SourceEnemies/shared.hxx464. NoPS4PKG/hardware.

- SeparateMessiahCameraState (newcamera.c/h,CMake) holdsground_clearance+validity;
  zero=unknownproperty,notoriginaldefault. Type38signedint+4->float->scalar1->
  float stores viaexplicitcamera_ground_clearance callback. Probehasseparateshared
  camera object; notactorfield,notviewtransform/collision/rendererintegration.
- Sharedtargetevidence:4642b3/d3 passesouterupdatecontextas462df0secondarg;
  462f16/1a=>global5ce300.45c0e0 writesfloat[target+1c4]. check_camera_clearance.py
  3000originalcomparisonsPASS,nohooks,twoalternatingtargets,actorunchanged.
- Query66VAIClass actuallyheader+104 (44ed52),NOTmutableAI+160. Addedheader_class
  toInstanceandinit/query. check_actor_queries13queries13312PASS;677ctorcases
  alsoverifyheader_classindependently. Instance/ScriptCallsctypesABIupdated.
- Bob13opscompleted,clearance100,class16branchthenCamera/type15flags0 arguments
  250/70,offset6382950,program503command1/op1. Nexthandler459430. Evidence
  bob-after-camera-clearance.logexpectedexit1. Noactualcameratransformyet.
- Sixsanitizertests,CallSub31,scalar266100invocations,viewer/PS4archivePASS.
  NoPS4executable/PKG/hardwareverification.

- Camera/Target type15/16implemented: signedint32+4 selector1,signedint16+8
  selector2 ->floatpairs. Separatecamera desired/current andtargetdesired/current
  fields+validity. ExplicitControls(u8interpolate,u32override_enabled,floatoverride).
  Interpolationdisabledcopiesdesiredtocurrent; enabledpreservescurrent/validity.
  Camera overrides enabledorderednonzerooldoverride;Targetleavesit. Original
  globals4f89d8/7fdd80/7fdb18. Probecontrols1,0,0explicitdiagnosticpolicy;static
  interpolationbyteis1butnotfullstartup/inputproof. Noactualsmoothing/rendering.
- check_camera_pairs.py3600original459430/4594f0comparisonsnohooksPASS;fields/
  operands/overrides/policy/actorunchanged. Clearance3000+CallSub31regressionsPASS;
  ctypesCamera/ScriptCallsupdated. Sixsanitizertests,scalar266100invocations,
  viewer/PS4archivePASS. Invalidsecondoperandfailsatomic,unlikeoriginalpartialwrite.
- Bob19opscompleted,Camera250/70,Target-120/20,clearance100. Sub_SetCameraNormal/
  Sub_ChangeStateToNormalcomplete. Nextquery28VGameCounter right2 atcommand30;
  original44e532. Needglobalcounterproducer/orderbeforewiring. Evidence
  bob-after-camera-pairs.log expectedexit1. NoPS4PKG/executable/hardwaretest.

- SharedMessiahGameState(newgame.c/h,CMake) counter+validity,query28global715390
  ignoremask,signedbitpattern; setknownsnapshot andisolatedmod32advance. Unknown
  statefailsquery/advance. Noimplicitactor/script/frameadvancement.
- Originalreset42e0ba/47239a=>0,444009=>2.463240globalstagecallsprogram46340a,
  increments463724; outer46425ecallbeforeactorloops4642ba/da. Completelevel/
  scheduler/restoreNOTimplemented. check_game_counter.py4096queries+4096increments
  and3resetblocksPASS;artifacts/game-counter-oracle.json.
- ActorprobeCLIoptionalcounter snapshot: --actor 1439 1 2 (or3). Withoutfinal
  valuequery28stillunknown; this avoidsclaiminganunexecutedbootphase. Badnegative/
  >u32/textargumentsverifiedexit2. Counter2=>19ops,query26mask8192atcommand33,
  missingworldcollision. Counter3=>19ops,type7SpawnActionID586,offset4852355,
  command30/op35,handler458d70. Bothlogs bob-game-counter-{2,3}.log exit1expected.
- NextimplementactualSpawnActionresources/playback (notjustcurrentIDassignment)
  andactor/worldattachment; snapshotbranchesarebothlegitimateprobeinputs,not
  provenfullstartup. Sixsanitizertests,scalar266,viewer/PS4archivePASS;noPKG/hardware.

- Animation decoder added in animation.c/messiah_animation.h, CMake/test target.
  Borrowed immutable archive + payload views, exact-name lookup, checked track/
  sample access, allocation-free and outputs unchanged on failure. All views
  must remain unmodified. Header field0/field4 and track meanings left opaque.
- anim.idx 1076*128: path within120bytes, offset+120,length+124 into anim.dta;
  padding contains junk, no archive decompression. 4696d0 reads raw payload.
  Packed header12: u16+0,trackcountu16+2,opaqueu32+4,samplecountu16+8.
  Track12: IDu16,3signed16*0.1f,offsetu32+8 to samples4signed16*2^-14.
  Original expansion469832..469997; floatconstants80c6ac..c4.
- check_animation.py allocator-only original oracle: ALL1076entries,67803tracks,
  1664595four-float samples bitwisePASS; artifacts/animation-oracle.json ignored.
  SevenASan/UBSan testsPASS; PS4staticarchivePASS. No visibleactoranimationyet.
- SpawnAction7 remains intentionallyunsupported. Action586 BobDeposses child
  path PC\ACTORS\BOB\XXX\BFLYFLP2.SKE (archiveoffset1095704,len7232), header34/34/
  1143111680/25. Action534BobIdle has BIDLE1G.XXX,BOBNIDL2.SKE,BOBNIDL1.SKE.
  Child28+payload: +0length then runtimepathptr,+4/+5bytes,+6percentage,+8cache,
  +0c/+10filters,+14sound?,+18next. 440a70 prepares/groupschildren,440700 merges
  animationresources;440910 selects group;446710 transition consumes it.
- Next trace group construction/selection and playback use before wiring type7.
  458d70 writes oldaction+184 before sameIDcheck,440a70 prepares, optional+2c
  constraint446a70, classmask gates then446710 and actor_flagsOR0x10000.
  446710 phase retention dependsactionflags+3&8, actor+164group,+168phase,+170counter.
  Do not emulate SpawnAction by setting current_action alone. No PKG/hardware.

- AnimationSequence added: borrowed immutable Animation parts, no payloadcopy,
  combinesrows, field0sumu16, laterrowIDs+precedingfield0sumu16, firstfield4 and
  samplecount. Matches440700. Rejectsdifferentsamplecounts/rowcountoverflow,
  originalhasunsafeoverreads/truncation. SevenASan/UBSantests+PS4archivePASS.
- check_animation_sequence.py full440700 allocator/freeonly oraclePASS1076real
  compatiblepairs (everyasset) +256synthetic2..4parts includingzero rows/samples,
  u16duration/IDwrap;139050rows3342150samplevectorsbitwise. Localreport
  animation-sequence-oracle.json. Pairsverifycodec,notactualactiongrouping.
- 440a70 groupsconsecutivechildren byexact+4byte,+0c/+10mask. Newgroup28:
  +0animationptr,+4thresholdbyte,+5initial0,+6initial255,+8(percentage<<16)/100,
  +0c/+10filters,+14resolvedsoundptr(ifchild+14!=-1calls43ee40(id,1)),+18next.
  Writesactionflagsbyte+3 intoexpandedanimationu16+10. Matchingnextchildmerges
  440700. Oddoriginaldetail: accumulatoratstack+0c addsFULLmergedfield0 each
  iteration; child+5nonzero storeslowbyteaccumulator into group+6; else stores
  lowbyte(accumulator-1) into group+5. Preservethisin futureoracle/nativebuilder.
- 440910 selection: ifnoaction+24groupsreturnNULLwithoutactorwrite. Elsealways
  calls439d30(random), scalesbyfloat809cc8 andcustomintconversion. Picksfirst
  group with byte+4>=signedrandom and filters+0c/+10 eitherFFFFFFFFor subsets
  of classargument/actorflagsargument. Writesactor+16c skippedgroupcountu8 even
  onnomatch, logs424170thenreturnsNULL. 440a10 collectsAIclassORfromactor and
  linked+230chain. Not yet implemented; mustincludePRNGstate/producers.
- NextgroupbuilderfromCMP+sequence, selection, then446710phase/transition. No
  SpawnAction shortcut, actualrenderedactoranimation/PS4executable stillpending.

- Added action_animation.c/messiah_action_animation.h +CMake: build validatedCMP
  actionresources from archive into caller-owned Animation parts/Group arrays.
  -2capacityquerysets counts,0success,-1invalid/missing. Countsonlypublish0/-2;
  discardpartiallywrittenarraysonfailure. Retaininput/arraysimmutable. Noaudio.
- Groupsequence combinesconsecutivechildrenequal+4/+0c/+10; preservesfirstchild
  speed(child+6<<16)/100,signedsoundID+20,actionflags+3. Exactoriginalinterval
  accumulatoraddsmergedfield0, wrapsrangebytes. Noexternalfilefallback needed
  forcurrentcorpus(allreferencedresourcesfound); missingassetexplicitfails.
- check_action_animations.py full440a70/440700 withallocator/free/resourceprovider/
  soundlookuphooks:1165actions,1759parts,1675groupsPASS;none missing. Payload
  providerindependentPythonexpansion(previousdecoderoracleverified); grouped
  header/metadata/soundlookupcallschecked. Notactualaudioorplayback. Bob534
  3parts/3groups;5861part/1group. artifacts/action-animation-oracle.json local.
- SevenASan/UBSantestsPASSincludingbuildertruncation/missingasset/empty/capacity/
  intervaltests;PS4staticarchivePASS. NoSpawnActiondispatchyet. Next440910selection
  +439d30PRNGand446710transition; thenplayback/skinning/rendering. Needrealruntime
  wiring; do not callresourcepreparation alone a workingport.

- Groupselection implementedin action_animation.c/h. ExplicitRandomwords[3]
  map4f70dc/e0/e4;next439d30: c=(a^b)+word0;a-=b^c;b+=a+c;returna>>17.
  Nativeunsignedmod32matchesoriginalsar17&7fff. Nonnullsnapshotrequired.
- selectconsumesonePRNGfornonempty, threshold=truncate(double(random)*exactfloat
  0.007782219909131527), firstgroupthreshold>=valueandfiltersFFFFFFFForsubsets.
  selectedSIZE_MAXonmiss;ordinalbyte skippedcountwrap;emptydoesnotadvanceor
  changeordinal. Noimplicitbootseed;471c31calls41c120thenaddsreturntoword0.
  Need startup/otherconsumers later; combinedlinkedAIclass remainscallerinput.
- check_animation_selection.py original439d30+440910onlymissloggerstub:8192PRNG
  fullstatecomparisons+4096selectionsPASS(2188hit1225miss683empty), includes
  256/257groupwrap;artifacts/animation-selection-oracle.jsonlocal. SevenASan/
  UBSantests+PS4archivePASS. NoSpawnActiondispatch/renderedanimationyet.
- Next446710 transition state (phase+168,previousgroup+178,frame+174,counters
  +170/+172,bodyradius/offset,rotation+6) thenactualplayback/modelskinning. Existing
  decoder/resourcebuilder/selector nowavailable; avoidID-onlySpawnActionstub.

- Positive446710transition implemented action_animation.c/h with standalone
  AnimationPlayback: borrowedaction/group/previous_group,phaseu32,model_flags,
  blend_left/total/previous_frame/current_action/body_radiusu16,body_offsetfloat,
  rotationfloat12. TransitionEffect rotatebyte/radiansfloat also reported.
  Inputs52validatedCMPbytes +selectedgroup +headerradius/offset. Atomicfailure.
- Ifoldgroupandblend_left0: previousframe=phase>>16 oroldfield0-1whenphase0;
  previousgroup=oldgroup;blendcounters=nexttype. Ifbothflags&8 proportionalphase
  useswrapped signed delta,addoldlength<<16ifnegative, x87longdoublecompute,
  storetodouble/customoriginalintconversion,onesignedendwrap. Elsephase0.
  Nextpercent0/100=>headerdefaults;elseoriginalscale/bodyoffsetmath. Setsmodel
  dirtybit1,currentaction/group/ID. Changednonzeroactioni16+6=>radiansfloat then
  full420b80Ymatrix(cos,0,-sin;0,1,0;sin,0,cos;0,0,0), sinefirststoredasdouble.
- check_animation_transition.py5000original446710comparisonsPASS:2500phasekept,
  2319newblends1654rotations. Hooks440a70/440a10/440910only;420b80runsoriginal
  withcapturehookthatdoesnotreplaceexecution. Bodyoffset/matrixbitwisehostPASS.
  Localanimation-transition-oracle.json. PS4libmruntimeNOTverified.
- Negativeactiontypesrejected(original4475f0notported);missing/zerooldgroupwhen
  preservingphasefails. StandaloneplaybacknotyetattachedtoActorInstance/script.
  NextwirecompletepositiveSpawnActionwithresourceownership/eligibilityandactor
  fields, thenposeinterpolation/skinning/render. Do notclaimrenderedanimation.

- Type7scriptdecode/callback added. Calls appended spawn_action(ctx,uint32id),
  Cinitializers+check_callsub.pyctypesupdated. Zerooprequiresnoservice. Shared
  integer_operand preservesoriginalsigned32->float->resolveddouble/customint.
- ActorpositiveSpawnAction servicein action_animation.c/h: callerpassesactor,
  playback,sharedrng,requestedID,next52record,preparedResources,combinedclass,
  headerradius/offset,previousIDptr,ordinalptr. Zero/guard/sameaction noops,
  classgatebothcomponents required;validclassrejectwritespreviousID. Transition
  publishesplayback/rng/ordinal andactorcurrent/corebody/actorflagsOR10000.
  Erroratomic unlikeoriginalpartialwrites;unsupportedconstraint+44/negative/
  missingresource/nomatchinggroup/inconsistentcurrentplaybackexplicitfail.
- check_spawn_action.py original458d70 +real440910/439d30/446710/420b80;
  hooksresourcepreparation440a70 andcombinedclass440a10only.3000casesPASS492
  switched2508skipped;1500additionaloperandcasesPASSincludingnonfinite/local/
  globals. ExplicitstopHOOK458df2neededaftercachedfullblocks (until-addressalone
  letUnicornrunpastbound). artifacts/spawn-action-oracle.jsonlocal.
- Native runtimetestexecutesactualtype7throughpositiveactorservice+transition,
  assertsactor/playbackanderroratomicity;sevenASan/UBSanPASS,CallSub31PASS,
  hostprobe+PS4archivebuildPASS. OriginalActorInstanceABIunchanged (previousID/
  ordinal/playbackexternal);ScriptCallsABIappendedcallback.
- HostBobprobe stillcallbackNULL: nextprovideownedcachedresources+explicit
  initializedplayback/sharedPRNG,wirecallback; doNOTimplicitinventbootstate.
  CanofferexplicitdiagnosticsnapshotCLI asgamecounterdoes,ortraceinitialctor
  toderiveinitialgroup/phase. Thenfollownextscriptblockerandposeplayback. Current
  buildnotrenderingBob,notPS4executable/PKG;fullgoalremainsactive.

- Hostscriptprobe optional10argvform: CMP --actor ID invocations counter
  animation-directory seed0 seed1 seed2. Strictu32seeds,explicitdiagnosticsnapshot:
  phase/blend0,rotationidentity,nolinkedactors,noscheduler/poseplayback. Initial
  groupselectionconsumesgivenPRNGthenSpawnActionsharesit. Original4456c8..44570d
  preparesinitialaction/440a10class/440910select;fullconstructorNOTclaimed.
- ProgramCacheownsanim.idx/dtabuffers+linkedCachedAnimationnodes(eachrecord,
  callerallocatedparts/groups). Nodesstablethroughwholeprobe;releaseallonexit.
  Callbackpreparesrequestedresourceexceptearlynoop,invokesverifiedactorservice,
  logsactualcurrent/previous/group/phase/blend. OldCLIstillcallbackNULL.
- Bob1439counter3directorymedia/extracted/app/pc seeds1,2,3:534group0=>586group0,
  previous534,phase0,blend3. FollowingStateExecutes;21opscompletedthenTYPE18
  command30/op37offset4852419. SourceBobGen.hxx209..212:spawnaction;stateOR;
  vector(_settoactorpos,TmpVector);vector(_copyy,TmpVector,FallStartAltitude).
  Nextrequiresactorworldposition+vectorruntime. Opbytes12100000000000002b000f00...
  FullpayloadlocalCMP. artifacts/bob-with-animation.log expectedexit1.
- Enabledscriptprobeinignorednative-hostbuildforsanitizedintegration. Seven
  scenariosPASS(twoPRNGsnapshots,legacy19ops,counter2query26,negative/overflowseed,
  missingarchive),noASan/UBSanerrors/leaks;sevennativetestsPASS. Evidence
  artifacts/animation-probe-checks.json. Hostonlychange,nofreshPS4codechange.
  Nextactorworldpositioninitialization/vectoropsorposeplayback;noPKG/hardware.

- ActorPositionnewstandaloneAPIinactor.c/h:floatpositions[5][3],u32valid.
  messiah_actor_position_init(out,header,size,spawn):copyspawn,ifheader[8]&8
  Y+=(u16header+32 -i16header+34+5)usinglongdoublethenfloat;copyto5slots+18/+24/
  +30/+3c/+48. Atomicrejectnonfinite/truncated. NoActorInstanceABIchange.
- check_actor_position.py4096original4455db..44564f nohooksPASS60bytesexact;
  artifacts/actor-position-oracle.json. Testnative_cmpincludesheight/nan/bounds.
  CMPactordescriptorhasNOspawnpoint. Originalconstructorinputcomescaller: e.g.
  44205a..442091worldrecord->4450e0. Needtracebackworldrecordplacement;noorigin
  defaultintroduced. Bobprobe still21ops/type18stop pendingposition/vectorops.
- Type18handler45a100 ->44db10(actor,flags,selector1,u16op+8)descriptorEBX;
  subcodetable80a860 indexedrawsignedu16op+10;15=>45a300 copyactor18/1c/20to
  vectorpayload[descriptor+4].26=>45a510 resolvesdestinationusingselector2,
  indexu16op+4;copies[sourcevector+4]bits into destdescriptor+4.25/27x/zhandlers
  45a4d0/45a550.44db10globalifflags&(selector<<4),elsescopedparameterremapif
  5ce328nonnull,elselocalactor218. Globalvectorpayloadmustbeowned/relocated;
  currentscope_copyonlycopiesdescriptors. Do notsilentlyuseoriginalserialized
  pointersortruncateCallSubparameters. Nextimplementboundedvectorstorage/scope
  resolutionandauthenticworldpositioninput,orcontinuevisibleposeplayback.

- Generalizedinternalvariables_from_cmp(data,size,ordinal,buffer,owner). Public
  actorwrapperstillrequiresowner5;newmessiah_global_variables_from_cmprequires0.
  SameMessiahActorVariablesownedlayoutcount*8then12bytespertype2/5,relativeu32
  offsets. vectoraccessorworksforglobaltoo. Capacity/overlap/errorsemanticskept.
- Hostprobe removedscope_copy; nowglobalfullownedbufferandnonactormodelocals
  fullownedbuffer. ScalarMutableScopeusesprefix/countasbefore. Fullbufferlocal
  variablesavailableinmainbutnotyetvectorcallback. NoCallSubABIchange.
- check_global_variables.py executes4b41f0..4b416c:globalvectorrelocationloop,
  hook424b50boundedstreamprovider returnsnext12bytes;413vars25vectors3604bytes
  PASSnormalizedoffsets+independentcopies. actorvariableoracle267actors2855vars
  171vectorsregressionPASS. Localreportsglobal-variables-oracle.json and
  actor-variables-after-global.json. Testnative_cmpglobalfixturechecksowned
  vectors,wrongowner,truncation,sourceoverlap. SevenASan/UBSantestsPASS.
- Scalarprogram266100invocations,Bobcounter3+animation21ops/type18,counter2
  query26allPASSexpectedoutcomesunderASan. HostprobeandPS4archivebuildPASS.
  Nexttype18scope/vectorops nowhaveownedglobalpayloads;authenticspawnposition
  stillmustcomefromlevel/worldrecord. NoadditionalBobopsorPS4playabilityyet.

- Addednativevector.c/messiah_vector.h+CMake. Type18sub15copiesvalidActorPosition
  positions[0]toownedvector;sub25/26/27copiesX/Y/Zbitstotype1/4scalar. Bounds/
  offset/type/parameterfailatomic. Paramsglobal=(kind&(selector<<4)), NOTalways
  bit16(forselector2bit32!). Local/globaldirectviaopflags(selector<<4). Source
  u16op+8selector1;componentdestu16op+4selector2. Parameterindices0..65535only;
  immediatedestinationsrejected. Original44db10wrapnotreproducedunsafe.
- ScriptCallsappendedvector_operation(ctx,op,size,activeMutableScalarScope*).
  RuntimepassesactivescopeincludingnestedCallSubparams. Cinitializersand
  check_callsub.pyctypesupdated. Probeownsfullbufferpointersincacheandverifies
  scopebasepointers;positionNULLuntilauthenticworldinputexists. Nooriginfake.
- check_vector.py4096original45a100+44db10sub15/25/26/27nohooksPASS(2730params),
  arbitraryfloatbits,fulltables/payloads normalizedpointers. artifacts/vector-
  copy-oracle.json. Native runtimetestactualcallbackposition/component+invalid
  payload/missingposition/immediateparamchecks. SevenASan/UBSantestsPASS,
  CallSub31PASS,scalar266100callsPASS,host+PS4archivebuildPASS.
- Bobstill21ops,butnowexplicitVector settoactorpos unavailable: actor world
  position not initialized. artifacts/bob-after-vector-service.logexpected1.
  Nextauthenticworldplacementtracefrom4450e0caller/levelrecord; position API
  andrequiredvectorcopiesready. AlternativeparallelprojectworkNOTauthorized;
  stayMessiah. NoPS4executable/PKG/visibleBobanimationyet.

- Foundrealspawnsource! 480fc6..481018 reads128byte3dxheader into sceneentry+1c.
  Flagsentry+14/+15(20/21decimal)enabled=>481091..4810c1 copiesheader+70/+74/+78
  (112/116/120decimal) toglobals71530c/10/14;715308=sceneentry. sentinelX=-1.0
  (80da40),NOTzero. 4f74d8runtimeoverride changesflags;restorecanreplacepoint.
  InitActornegativeposition45ed70..45eda8passes71530cto4450e0. SourceInitScene1
  InitActor(Bob1,0,Gactorangle,"luder")routesimplicitpositionratherthanscalar0.
- Addedmessiah_3dx_spawn_point(header,size,out):0finite,1X=-1unchanged,-1invalid/
  nonfinite. Header-onlymetadata,notfullmeshvalidation. check_spawn_point.py
  319realheadersoriginal481091..4810d1nohooksPASS;SCN8inventorydefaultflags:
  city1=S1R4;city3=ACS02;City2=STOR_04;C3_Mz=MZ_02;cryo=CRYO03;priest=ARENA01;
  redlite=RLHSNG2C;satan=SATAN. All319headershavepoint(notallsimultaneousstarts).
- Probeoptionalargv11finalspawnsetpathafterRNGseeds. Readsheaderandactorposition
  initializer;cache.positionnowpassedvectorcallback. Selectedsetexplicit,no
  implicitdefault/noassumedboot. CommandCMP --actor1439 1 3 pc 1 2 3
  pc/3dxprj/S1R4.3dx =>spawn(-570.757080078125,190.0872802734375,6310.77978515625),
  adjustedactorY225.0872802734375. 534=>586,thenbothvectorcopiesexecute23ops;
  NEXTquery26mask8192command33missingworldcollision. artifacts/bob-with-spawn-
  point.logexpectedexit1. Counter3diagnosticnotoriginalstartupclaim.
- SevenASan/UBSantestsPASSincludingmetadata0/-1/nan/truncated;sanitizedprobe
  realspawn23ops/legacyunknown21ops/missingfilePASSexpectedexit1. NativePS4
  archive+hostbuildPASS. Localspawn-point-oracle.json. Nextattachactorworld
  collisionusingactualselectedset+position,thenrendererpose/skinning;noPKG.

- Ground-check input traced: original448a9f..448b18 computes start from actor+30
  plus vector+1ac (three subtracted double constants all zero), rounds floats,
  endY=startY-20. Radius=u16actor+19e*1.0. Added collision_ground_sweep API,
  bounded finite inputs/overflow/atomic output. Original448b63..448bca args:
  scene=actor+234,kind0,iterations1,mode1; remaining optional state still caller.
- check_ground_sweep.py nohooks4096cases geometry+args PASS; localreport
  artifacts/ground-sweep-oracle.json. SevenASan/UBSantests and PS4archive PASS.
- Actual query26 producer448bed..448bfc copies5b1990=>actor+1cc; also461dc3 and
  4628de movement paths. Action+3flag10 skips solver in ground-check path; must
  model gate and upstream vector+1ac before live integration. +30 and+18position
  slots agree at construction only. Do not claim ground sweep alone moves Bob.
  Probe unchanged23ops/query26. Next run verifiedgroundinput throughscene solver
  and apply correctactor state; complete runtime/rendering/PS4 still pending.

- Added messiah_scene_ground_check: explicit scene/base/offset/radius, requires
  kind0/mode1/iterations1/positive radius; runs existing scene_move, atomically
  commits Move and CollisionState material+validbit, preserves angles. A genuine
  miss clears prior material. Caller applies action gate; no actorpos update.
- ASan/UBSan fixture floor hit with8192+ownerflags, query26, subsequentmiss,
  budget/config failure atomic PASS. Seven tests +PS4staticarchive PASS.
- tools/check_ground_scene.py real319files630checks308contacts322misses PASS
  vs independently prepared native scene_move; diagnostic header/floor points,
  NOT independent original oracle. artifacts/ground-scene-integration.json.
- Important remaining input: actor+1ac offset is transformed/updated through
  pose path44c2dc..44c350. Do NOT set zero and call arbitrarycounter snapshot
  authentic. Groundresponse beyond material copy still pending. Bobprobe remains
  23ops/query26. Next attach pose-derived offset/scene to runtime, then renderer.

- Corrected previous unsupported animation prerequisite:442a73..442a7f writes
  header i16+38 to actor+1b0; constructor zeroing4452c1..4452ca sets X/Z zero.
  Existing core.feet_offset/radius already authentic.44c2d0 receives scalar
  deltas (45d042/45015b), not evidence of mandatory animation-based init.
- Probe optional argc12 final u16ground-owner-flags enables explicit constructor
  ground snapshot before script invocation. Fully reads spawn3DX, bounds scratch
  to1Mnodes, checks initialaction flag16gate, uses position[2] (actor+30),
  offset=(0,core.feet_offset,0), radiuscore.feet_radius. Ownerflags provided as
  diagnostic input, NOT inferred SCN flags. Collision query callback nowwired.
- Bob1439 counter3 pc seeds1/2/3 S1R4.3dx 0: radius30offset0,1query0contacts,
  material0fromrealmiss. Passesquery26, nextquery3 mask510 command34,23ops.
  artifacts/bob-initial-ground.log. No wholeboot/scheduler/currentframe proof.
- Sanitized realground/legacyquery26/invalid65536/missingfile PASS.7testsPASS,
  hostprobeandPS4archivebuildPASS. check_actor_core freshsharedlibground-probe.so
  2213cases165realheadersPASS, artifacts/actor-core-ground-oracle.json.
  Next identifyquery3/input service or build actual tick+renderer; noPKG.

- Query3 is VAction (notinput): table80a3b0+3*4 =>44e257, unsigned actor+182,
  ignoresmask. Addedactor_query case3 current_action. Query61 VOAction44ec74
  unsigned+184 ignoresmask. Probe returnscache.previous_action onlywhen
  playback.action initialized; SpawnAction alreadymaintains it. NoABIchange.
- check_actor_queries.py now14queries14336nativecomparisons +1024original
  previous-actionreads PASS inclhighu16anddifferentinitialaction/masks.
  artifacts/action-queries-oracle.json. RuntimeSpawnActiontest query3 seesnewID
  undermasks0/510. SevenASan/UBSantests+PS4archivePASS.
- Bob explicitgroundcommand nowstopscommand45 operation58 type4 call208,
  serializedoffset4853571,23operations. SourceDefines.h confirms208AIupdateAIvars
  andBobGen.hxx invokesit beforeAIcheckfortarget. artifacts/bob-action-history.log.
  Next implementAIstate/init+update208 (notemptycallback), oractualtick/rendering.

- Traced Call208: dispatch451620 table80aae0[208]=>457ad0 calls4b9850.
  Update computes signed health/headerhealth*100 intoAI+a8 usingx87/intbits,
  ifAI+178 enabled calls4b8530(grouphealth) and4b8660(group/worldstatistics),
  handles target/groupdistance; thenAI+6c*=float0.949999988079071, increments
  +0c/+14, copies+04=>+08, clears+164 unlessclass+160bit80000000.
  Cannot skip group branch: constructor4b82f0 sets+178=1, allocateszero64group.
- Added ai.c/h MessiahAIState ownedrecord444+group64+valid. Nativeinit copies
  alloriginalheaderfields, modes14/14, explicitserialarg, no global effects.
  +17apointer normalizedzero, inlinegroupowned; no pointer dereferenceallowed.
  Returns1noAI(type&18==0),-1invalid, bothatomic. CMakewired, cmp test covers
  noAI/invalidatomic + signedbyte/wordfields/groupclear. ProbeownsAI snapshot
  serial0explicit; noABIchanges toActorInstanceorScriptCalls.
- check_ai_init.py original442b74..442c55+4b82f0 onlygroupallocatorhooked,
  fullrecordsnormalized+group+serialincrementcompare2133cases85realheadersPASS.
  artifacts/ai-init-oracle.json. SevenASan/UBSantests+PS4archivePASS.
  SanitizedBoblog artifacts/bob-ai-init.log still208command45operation58.
- Next implement4b9850 with group/world relationships; 4b8530 averageshealth
  throughAI+182linkedactors;4b8660 invokes4b8590 and worldlist5d25b4, notno-op.
  Originalgroup fields initiallyzero. Keep realtarget/world referencesowned.

- AddedAIWorldActor(ai*,flags,type,attached_next,group_next), SIZE_MAXends;
  group_statistics(world,count,leader,budget,out{health,strength,balance}) implements
  4b8530+4b8660 inclreal4b8590 attachmentstrength, pure/atomic. AllAIworldentries
  validrequired; explicitlinks,boundedvisits,invalidindices/cycles/divfaultfail.
  Healthsum+a8, strengthfrom+98 withstrictdistance(+9c,+a0), zerostrengthtype10
  specialrule, divisorleader.group0+1. Worldclassmaskffff9fff, flags100, nonzero
  strength; alliesintersectclass, enemiesdon'tintersectclassorrecord168; balance
  wrappedallies*100/enemies or10000. Preserve32bitwrap/signeddivision.
- check_ai_group.py nohooks original4b8530/4b8660/4b8590 2048worldsnapshotsPASS,
  1426nondefaultbalances. artifacts/ai-group-oracle.json. Testsatomicbudgetcycle,
  Cfixturezeroattachmenttype10/invalidindex/divzero. SevenASan/UBSantests and
  PS4archivePASS. Full208 stillpending; probeunchanged.
- Next compose208healthpercent,groupstats,targetposition/distance/targetAIreset,
  scalar0.95decay/counters/class-dependentreset. Nativeworldindices nowavailable;
  needactualworldregistry/links and sharedgroupownership for fullruntime.

- Implemented messiah_ai_update(world,count,leader,health,headerhealth,target,
  grouptarget,positions,scratch,capacity,budget,out{state,reset_target}). Full
  4b9850 arithmetic+groupstats+targetstrength/reset+targetposition/direction/
  distance+0.95decay+counters/mode/classreset. ExplicitAIworldandindices only;
  sharedgroups/worldregistry notyet. Callercommits targetreset and state; self
  targetresetalreadyincludedbefore+14increment. Headerhealth0rejectatomic.
- Extendedprecisionhealth thenoriginalcustomdoubleintbits; distance roundsdelta
  tofloat, squared=(z*z+y*y)+x*x, sqrtl andnormalizedfloatdir. Verifiedfulloriginal
  including4200d0 nohooks. scratchrootpointerrestoredonsuccess/failure.
- tools/check_ai_update.py2048cases1251targetresets wholeoriginal4b9850 PASS
  normalizedrecord/groupbytes. artifacts/ai-update-oracle.json. Nativecmp tests
  state/inputatomic/selftarget/capacity/invalidtarget/headerzero; runtimetestcall
  208actualAIcallback+missingservicefailure. SevenASan/UBSantestsPASS.
- ScriptCalls APPENDED ai_update(ctx). UpdatedCpositionalinitializers andctypes
  check_callsub.py;31CallSubregressionPASS. PS4archivebuildPASS.
- Probeai_update callbackusesexplicitisolatedoneactorworld headerhealthfromCMP,
  no targets/links. Bob1439counter3pcseeds1/2/3S1R4.3dx0 now24operations,
  next201AIcheckfortarget(command45op59offset4853603); artifacts/bob-ai-update.log.
  Next targetacquisition201+worldregistry or actualtick/visibleactorpose. NoPKG.

- Traced201dispatch table80aae0[201]=>4575e0. Operandinterval=signedu16op+8
  resolvedselector1 via44d990 thenoriginaldoubleintbits; key=u32op+24;
  force=(signedu16op+10!=0) withoutscalarresolution. Calls4b79b0(actor,key,
  interval,force). It queriesactor+220timerlist44d8d0; due iff signeddeadline
  < signedactive_time(+190) ORforce. Missingdeadline=-1. Equalitynotdue.
- AddedAITimers ownedcapacityboundedarray/get/set/due. Firstmatchlookup/update,
  prependnewkey, original32bitkeys. Noalloc/pointers/counteradvance. Failureatomic.
- check_ai_timers.py original44d910(onlyallocatorhook)+44d8d0+4b79b0gate
  2048cases66allocationsPASS; artifacts/ai-timers-oracle.json. Nativecapacity/
  malformed/signedtime/force testsPASS;7ASan/UBSantests+PS4archivePASS.
- Remaining4b79b0aftergate calls4c8bd0(floatbits3ffeb852,byte0) forjitter;
  deadline=integerbits(double(jitter+signedwrapped(active+interval))), writes
  via44d910. Force=>direct4b7ab0(actor,interval), else4b7870(actor,interval,
  callback4b7ab0) queue. Do notskip201asno-op. Probeunchanged24ops/201.

- Added ownedAIWork{size_tactor,int32argument,uint32kind} +AIWorkQueue.
  work_push mirrors4b7870: dedupactorONLY, preserveexistingkind/argument,
  prependnew; fullcapacityfailureatomic (duplicateatcapacitystill0).
  work_step mirrors4b7910: oldestFIFO, verifyactorinexplicitliveAIlist,
  run callbackonlyiflive, dropdead;oneitempercall. Nativecallbackfailure preserves
  queue;callbackcannotmutatequeue. Tokensnotoriginalpointers.0removed,1empty,
  -1invalid/callbackfailure,-2budget. No actualtargetsearchcallbackyet.
- check_ai_queue.py4096mixedops1337steps641callbacks1340allocations PASSvs
  original4b7870/4b7910 withonlyalloc/free/callbackhooks; allqueuestates/callorder
  compare. artifacts/ai-queue-oracle.json. Nativeboundary/failure testsPASS;
  sevenASan/UBSantests+PS4archivePASS. Probeunchanged24ops/201.
- Next4b79b0deadlinejitter4c8bd0 and4b7ab0targetselection/visibility, then201
  callbackwiring. Do notdeclarequeueing alone AIsearchfinished or drop livejobs
  withmissinghandler. Fullworldregistry/tick/actorpose/rendering/PS4stillpending.

- Added target_schedule_prepare(timers,key,actor_time,interval,force,crtseed,out)
  puredecision{nextCRTseed,deadline,due,immediate}. Skipsdon'tconsumeRNG.
  4c8bd0 callsCRT4dd3f5 global4fb020 (NOTanimationRNG):state*214013+2531011,
  ((state>>16)&7fff)-16384 times2^-14 timesexactfloat1.9900000095367431640625.
  Addsignedwrapped(active+interval) inlongdouble;rounddouble+customintbits.
  Force=>immediate,otherwisequeued. Caller mustcommitdeadline/RNG+workacceptance;
  helperdoesnotmutatetimersorqueue anddoesnotenable201yet.
- check_ai_schedule.py original4b79b0 includingrealRNGandtimerset, onlyalloc
  hooked;stop4b7a6eor4b7aa2 beforesearch.4096cases2496due1681forcedPASS.
  artifacts/ai-schedule-oracle.json.7ASan/UBSantests+PS4archivePASS.
- Next implementactual4b7ab0 targetselection/visibility+worldregistry. Timer,
  deadline/RNGdecision andqueue nowready; operation201stillunsupported, Bob24ops.

- Added messiah_ai_search: complete4b7ab0 perception policy over explicit owned
  snapshots and separate AI/object index orders, max20 contacts. Angle4478f0,
  AIvisibility4b8e60 and objectray42b0d0 remain required read-only services;
  missing/failed services fail atomically, never assumed clear. No201 wiring yet.
- AI filters self,parent,serial,state100,mode100000; resets visitedAI18f only
  after filters. Header100/AIb4 range scales7 (flag10000000) or2 (flag4000),
  initial gate uses RANGE^4 exactly; actual visual gate uses RANGE^2. Signed
  absangle including INT_MINwrap < AIac. ParentAI168 overrides ownclassmask.
  Enemy mask/class160+164 and currenttarget govern visibility call and kind1/2.
  Sound fallback exactfloat1e-4*attenuation*sensitivity*actionnoise >double0.2,
  or distance2 < double(((bodyradii sum)*float0.7)^2); kind0, flags2/4.
- Objectlist category>=18, range=header100*3 squared; sightpoint from bone118
  translation, same scene uses scene token else SIZE_MAXglobal. Sight or sound
  ->kind1flags8. Finalflags&6 resetelapsedAI18 and updatepreviousflagsb3;
  otherwise elapsed+=intervalwrap32. Search does NOT assign currenttarget.
- Result owns20 index/kind contacts +flags/previousflags/elapsed; separate seen
  buffer represents AI18f effects. Pointer bytes are never populated. Scratch
  expendable; outputs+seen failureatomic. Traversal/validation budget, reject
  duplicate listindices/nonfinitepositions/invalidAI. Caller commitsall effects.
- check_ai_search.py 2048randomworlds7406contacts,3full lists,kind0/1/2 counts
  3162/3231/1013 PASSvs entire4b7ab0 with ONLY angle/visibility/ray/logging hooks.
  Exact callorder/arguments compared:11991angles771AIvisibility1419objectrays.
  This verifiespolicy, NOT original geometricservices or liveworldintegration.
  artifacts/ai-search-oracle.json. Atomicmissing/failedservice,budget,duplicate
  testsPASS;7ASan/UBSantests andPS4staticarchivePASS. Still noPS4executable/PKG.
- Next implement4478f0 angle and4b8e60 visibility using actual modelpose/world
  scene state, then worldregistry/scheduler201 integration. Probe remains24ops
  stopping201. Do not bypasssearch for isolatedBob or count policyoracle asAIplay.

- Implemented messiah_ai_sight_angle for full4478f0 via existing verified
  collision_normalize420090 and collision_angle44df80, then original integerbits.
  Uses float-rounded(observer.xz-target.xz), facing(rotation[2],-rotation[8])
  from actor+78 matrix. Bone argument unused by original; no modelpose needed
  for this angle specifically. Units4096/revolution, coincident/zero vectors
  retain original1024 behavior. Reject nonfinite consumed components/overflow
  atomically; Y and other rotation components intentionally irrelevant.
- check_ai_sight_angle.py8192cases1639coincident PASS entire4478f0 nohooks.
  artifacts/ai-sight-angle-oracle.json. check_ai_search.py --real-angle now
  executes original4478f0 and nativehelper instead of fake angle returns:
  2048worlds6682contacts11712angles304AIvisibility596rays PASS,4full lists.
  artifacts/ai-search-real-angle-oracle.json. Visibility/ray remaincontrolled
  stubs; this is NOT fullworld visibility proof.7ASan/UBSantests+PS4archivePASS.
- AI standalone sharedlibrary now links native/src/collision_math.c too.
  Next4b8e60 visibility, thenactualscene/worldservices201. Probe24ops unchanged.

- Implemented messiah_ai_visibility full4b8e60 control/endpoint selection with
  required ray service. BOTH model+5c arrays must exist for either actor to use
  bones. Then nonzeroheader118 uses selected bone translation; zero usesactor
  position. If eitherarraymissing BOTH useposition. Same scene token retained,
  different scenes->SIZE_MAX global; rayradius0,iterations1,othermodeflags0.
  Nonzerohit normalized1. Missing/failedservice or nonfinite selectedendpoint
  fails atomically. No pose synthesis or assumption of clear visibility.
- Important discovered global5b1930 is query.kind used by42a270, not justdebug.
  4b7ab0 sets1; each4b8e60 sets1 foritsray then resets0, so subsequentdirect
  object rays use0 after anyAIvisibilitycall. API object_blocked now accepts
  int32 query_kind afterscene. Search tracks localray_kind; visibilitypasses1.
  Original oracle checks kind on eachray, notjust endpoints/scenes/hit.
- check_ai_search.py --real-angle --real-visibility executes real4478f0 and
  real4b8e60 (only42b0d0ray/logging stubbed).2048worlds6698contacts11712angles,
  304AIvisibilitycalls900rays,4fulllistsPASS. artifacts/ai-search-visibility-oracle.json.
  Nativeallfourmatrixpresencecases,bone0,same/diffscene,nonzerohitnormalization,
  missing/failedserviceatomicPASS.7ASan/UBSantests+PS4archivePASS.
- Next connect ray service to scene collision: existing scene_move supports
  radius0 onlymode0, iterations1. Must forward explicit query_kind (1or0above),
  trace42b0d0/42a270 zero-radius flags before integration. Global traversal needs
  realworldscene registry; existingcollision is serializedinitialposeonly.
  No201wiring yet,probe24ops. NoPS4executable/PKG/hardwareplay.

- Added messiah_scene_sight_ray initial-single-scene adapter. Requireskind0/1,
  mode0,iterations1; initializes radius/lower/flags0, runs existing scene_move,
  commitsMove+blocked=(flags!=0) atomically. Failure preservesboth. No guessed
  endpointdistance, noactor movement, no global scene resolution yet.
- tools/check_sight_scene.py composes actualmessiah_ai_visibility endpoint
  selection withactualnative scene collision via requiredRay callback.319local
  3DXfiles3810rays1242blocked2568clear,3810visibilitychecksPASS. Bothpositionand
  selectedboneendpoints exercised; missing/global scene servicefails explicitly.
  Kind0versus1 changes12results. Rayscompared to directnative movement; thisis
  nativecompositionevidence, NOT originalfullsceneoracle orlivegameplay.
  artifacts/sight-scene-integration.json. Nativefixture hit/zero-length/error/
  budget/failureatomicPASS.7ASan/UBSantests+PS4staticarchivePASS.
- Next original42a270 NULLscene traversal (globalregistry/candidates/order) and
  liveworld scene/actor registration, then201scheduling+search integration. Ray
  backend currentlyserializedinitialpose; mustnotcall one-scene resolution a
  completeglobal ray service. Probeunchanged24ops/201; noPKG/hardwaregameplay.

- Traced NULLscene42a270: global715320 linkedlist, nextscene+20, enabled+16
  andloaded+17 bothnonzero required. All eligible429760 queries share SAMEsweep
  upper/association before single response. Neverrunseparate scene_movements
  thencombinepositions. Global42ae61 testsaccumulatedmaterialpointer, so after
  firsthit latereligibleowner_flags accumulate evenif no nearerhit; finalmaterial
  propertiesonlyfromfinalnearesthit. Originalspecialobjectflags canaccumulate.
- Added MessiahCollisionScene{view,owner,owner_flags,enabled,loaded}, ordered
  registry and messiah_world_sight_ray(selectedindex orSIZE_MAXglobal). Owner
  tokensunique/nonzero; scene_budget boundsvalidationincludingduplicatechecks
  andtraversal. Onegenericcollision_move withworldcallbacksharingcontacts across
  scenes. Failureatomicresult+blocked; scratchworkspaceexpendable. No dynamic
  poses/cache/liveSCNregistration. kind0/1,mode0,iterations1 required.
- Nativefixture verifiesone sharedresponse, globalownerflagaccumulation,
  selecteddisabledskip, globalfallbacktolaterenabledscene, emptyregistryclear,
  invalidduplicateowner andbudgetfailureatomic.7ASan/UBSantests+PS4archivePASS.
- check_sight_scene.py extended adjacentassetpairs as2scene registries.3798world
  rays across319filesPASS blockedunion andnearestfraction versus independent
  single-scenequeries; earlier3810rays/visibilitychecks stillPASS. Theseare
  nativecompositionchecks, NOT originalendtoendworldoracle. Localreport
  artifacts/sight-world-integration.json. No claims aboutrealconnectedrooms.
- Next populateownedscene/actorworld fromactualSCN/spawnsets, connect201 queue/
  search andperceptioneffects. Worldraycore nowacceptsregistry; noactualworld
  loader/scheduler yet. Probe24ops/201 unchanged. NoPS4PKG/hardwaregameplay.

- NativeSCN reader added (scn.c/messiah_scn.h). Borrowedimmutablefileview,
  exact8+count36size/marker127/nameNULvalidation. Entryid=u16+0,ownerflags=u16+2
  (oldPythonreader calledwholeword sequentialindex becauseallrealflagszero).
  filename+4,initialspawn/load20/21,enabled22,serializedloaded23,opaque24..27,
  opaque serializedmodel/next28/32. Neverdereferencediskpointerwords.
- Initialownedstate mirrors48101d..481058: loaded0,opaque[1]=255, optional
  selectedindex overrides20/21; otherwisepreserved. nextindex=fileorderorSIZE_MAX
  (4810d1..481103links). Doesnotactivate/fullyloadscenes. All8SCNhaveenabled0,
  loaded0 on disk, exactlyone initialspawn/loadpair1. Cryo/satan opaque24nonzero.
- check_scn.py8files319entries byteexactandfilenameresolutionPASS;957original
  pre-loadinitializationcases nohooksPASS. artifacts/scn-init-oracle.json.
  Nativebounds/ownerflags(nonzero)/nonsequentialID/pointerwordpreservation/
  failureatomic testsPASS.7ASan/UBSantests+PS4archivePASS. CMakeincludesscn.c.
- Next load/activate scene via47de80 (called48107f forinitial_load), theninitial
  spawnpoint481091..4810d1 setsenabled1; populateworldregistryfromtheseactual
  states, notallroomsactive. Originalmodelheaderreads128bytesbeforefullload;
  scene+1c receivesheaderpointer, scene+17cleareduntilfullload. Still no201world
  integration,probe24ops/201; noPS4PKG/hardwareplay.

- Traced47de80: call41f5b0(scene,global4eab18,budget), retainitsreturnwork;
  ifscene.loaded17zero return. Else setenabled16=loaded17=0, call47d080(model,
  scenename,global4eab18), setloaded1enabled0, call47e860(scene) restorepersisted
  state. Restore canchangeenabled. Thusraw3DXopen aloneisNOTentiresceneload.
- Addedmessiah_scn_load withrequiredadvance/finish/restore stagedresource services;
  nativecontrollerfailureatomicstate+used. Missingreadyservicesfails ratherthan
  pretendingloaded. Exact ordering/stateobservations,partial/ready returnwork.
  check_scn_load.py2048cases1051completedPASSoriginal47de80 withonlyresource/
  restore/logging hooks. artifacts/scn-load-oracle.json. Thesearecontroller
  tests,NOTactualstreaming/restoredworldproof. NativefinishfailureatomicPASS;
  7ASan/UBSantests+PS4archivePASS.
- 41f5b0 stream globals500464(active),50046c(stage); jump table806f1c20entries.
  Stages0..14 call41d0e0,41d4f0,41d650,41d6d0,41d920,41d9d0,41da70,41db00,
  41db90,41dd80,41d1e0,41d480,41d310,41d380,41d430. Laterhelpers41de30,
  41d160,41e3f0,41cf40; final47ca30 and41cef0 beforeloaded17=1 at41ff5e.
  Budgetisclockwork/time notsimplefilebytes (41c120 clockcalls betweenstages).
- 47d080 handlesadditionalmodelpostprocess/matchingreferences;47e860 searches
  savedscenesglobal5d25bc byfilename andrestoresobjectrecords matchedbyobjectID
  (+d0), thenotherstate. Freshworldempty5d25bc exitswithoutchanges. Needactual
  stageimplementation/validateexisting3DXparsercoverage +postprocess next,
  notanotherfakecompletioncallback. LiveSCNworld/201stillunwired,probe24ops.

- Filled actual3DXloadergap stage10/41d1e0: previously mesh3dx_open skipped
  68Btriggerrecords+extras, now messiah_3dx_trigger exposes ownedindices/spans
  withoutmodifyingdata/ABI. Fixedrecordsstart geometry_end+header40+header44;
  countheader20; records68B thenextrasinorder. Flagsu16+42, targeti16+44.
  Activeiff !(flags&40)&&!(flags&2000)&&(flags&2bf). Inactive noextras/noresolve.
  NegativeobjectID=>nomesh;otherwisefirstmatchingmesh object+208u16. Missing
  requiredIDreturns-1 insteadoriginalnulltraversal. Auxifflags20andword+36:
  152B; payloadifflags200andword+60: thatmanybytes. nextindexorSIZE_MAX.
  Scanbudget/failureatomicoutputs; no originalpointerfields followed.
- tools/check_3dx_triggers.py comparescomplete41d1e0 withONLYboundedfileread
  hook.319files2053triggers2009active1166meshlinks266auxiliary0payloads PASS.
  Compared linkedorder, references, allreadspans andunchangedsource. Local
  artifacts/3dx-triggers-oracle.json. Syntheticnativepayload/negativeID/disabled/
  missingref/truncation/budget testsPASS;7ASan/UBSantests+PS4archivePASS.
- Triggerexecution/auxiliary152Brecordmeaningnotyetimplemented. Nextother3DX
  skippedresourcegroups/postprocess reference linking; actualSCNloaderbackend
  stillmissing. This is real loaderdata exposure, notcompletedscene/gameplay.

- Exposed152Bmodelrecord binding via messiah_3dx_binding, correspondingto
  41d0e0 load/nextlink and41d160 resolve. Header22count, arrayat128. Record
  selectoru16+140,objectIDu16+142: lookupONLYifboth!=65535. Firstmatching
  meshobject+208u16 wins; missingmatchVALIDSIZE_MAX (unliketriggerrequiredref).
  Serializedword+144 preservedopaque, neverpointer; skippedlookupdoesnotresolve.
  nextindexorSIZE_MAX; restrecordsemanticsnotdecoded. Budget/failureatomic.
- check_3dx_bindings.py319files761records313lookups313matchesPASScomplete
  original41d160 nohooks. artifacts/3dx-bindings-oracle.json. Synthetictests
  missingmatch/firstduplicate/skip65535/opaque-pointer/budget/truncationPASS.
  7ASan/UBSantests+PS4archivePASS. No modelrecordexecution/sceneactivation yet.
- Nextremainingloaderresourcegroups andruntimebindings/postprocess47d080;
  SCNservicesstillneedactualbackend, notstubsuccess. Probe24ops201unchanged,
  noPS4PKGorhardwaregameplay. Currenttaskhasmadeparser/linkingprogress only.

- Exposed modelgroups/nodes via messiah_3dx_groups/group_link, original41d4f0.
  Header36 groupcount,header38 totalnodes; afterheader128+header22*152:
  group16Barray, thenpergroup count*28Bnodes, thenpernode byte18*4 globalnode
  indices andoptional280Bauxwhen groupu16+8&1. Originalrelocates eachu32index
  tobaseallocatednodepool+index28. Nativekeepsindicesandimmutablefilespans.
  Validates sumgroupcounts==headertotal andallrefs<total. Cyclesallowed.
  Two-pass validation preservesBOTHoutputarraysonfailure; budgetcounts groups,
  nodes,links eachpass. Requiresdisjointarrays/input. No graph execution yet.
- check_3dx_groups.py complete41d4f0 withONLYfile-read/allocatorhooks PASS:
  319files871groups3271nodes5656links128auxiliaryrecords. Comparedreadspans,
  globalnodepointerrelocation, groupnodebase pointers, returnworkcount(original
  excludes280Bauxbytes). artifacts/3dx-groups-oracle.json. Nativecycles,
  badlastlink/countmismatch/budget/capacityatomicPASS;7ASan/UBSantests+PS4archive.
- Next remaining resourcegroups/grid and postprocessing references, thenactual
  SCNloadbackend/world201integration. Parsers exposemoredata but doNOT claim
  fullyloadedruntime. Probe24ops/201 unchanged; noPS4PKG/hardwaregameplay.

- Exposed optional3DXgrid via messiah_3dx_grid/grid_cell, original41d650.
  Header84presence; after152Brecords+groupgraphs comes32Bgridheader then
  productu32dimensions(+16/20/24)*4 cells. origin3float+0, integerparameter+12
  (realfirstexample256, NOTfloat); +28originalrelocatedpointer ignored.
  Group-pass reused tolocategridwithbounds/budget; dimensionsmultiplychecked,
  cellsflatopaqueu32. Spatialaxisordering/cellmeaningnotinferred.1absent,
  -1malformed,-2budget;outputfailureatomic. No runtime spatial query yet.
- check_3dx_grid.py complete41d650 withONLYfile-readhook plusindependentlayout
  walk PASS319files319grids3308619cells. Header/relocation/workcountandallflat
  cellsverified. artifacts/3dx-grid-oracle.json. Nativeabsence/indexbounds/
  truncation/dimensionoverflowatomicPASS;7ASan/UBSantests+PS4archivePASS.
- Next actualruntimeconsumer ofgrid andremainingloaderpostprocess, thenfull
  scene resources/worldintegration. Current additions aredecodedloaderdata,
  notfinishedplayableport. Probe24ops/201stillunwired,noPS4PKG/hardwareplay.

- Found actualgridconsumer46b630 via46d6ad(model+54 passedarg3), notcollision
  query'sunrelated+54fields. 46b630..46b855 computescellcoords andtrilinear
  neighboraddress; laterinterpolatesindividualcellbytes. Callerpassesactorbody
  radiusandbyteflag too; remainingfunctionnotyetimplemented/semanticnamed.
- Addedmessiah_3dx_grid_position: signedpositiveparameter=cellsize; original
  inverse1/size inx87extended, max(position-origin,0)*inverse, rounddoublefor
  originalcustomintegerbits, retainextendedfractions. Uppercell>=dimension-1
  setsindexdimension-2 andfractionZERO(not1!). xfastest,ythenz. X/Yfractions
  remain80bit, Zroundsto64bitat46b7cd. Validateddims>=2/productcount/finite.
- check_grid_position.py8192casesPASS original46b630..46b821 nohooks; x/y80bit
  bytes andz64bitfractioncompared, allindicesandflattenedbase. Initialoracle
  setupcorrectedpositionarg2 (arg1isoutput/otherpointer). Localreport
  artifacts/grid-position-oracle.json. Nativeedge/invaliddims/zero-size/NaN
  failureatomicPASS;7ASan/UBSantests+PS4archivePASS.
- Next46b855 onward: bytechannels interpolation, originalintegerconversion
  intermediates, output/callerradiussemantics. DoNOT substituteordinaryfloat
  trilinearlerp withoutcomparison; upperboundaryandroundingalreadyunusual.
  Scene/runtimeintegration201stillpending;noPS4PKG/hardwaregameplay.

- Added messiah_3dx_grid_sample, original46b630..46bd6c: first three byte
  channels of eight neighboring cells. Extended XY weights; each plane sum
  rounded to double then original integer conversion and low-byte extraction,
  before Z interpolation using double fraction/complement and float outputs.
  Fourth cell byte unused here. Upper boundary retains original fraction0.
  Validated cell spans and coordinate helper; output unchanged on failure.
- check_grid_sample.py PASS8192 no-hook original-prefix comparisons, all three
  float outputs byte-exact; random byte grids plus uniform/0/127/255 channel
  fixtures, interior/negative/upper coordinates. Unit fixture distinguishes
  per-plane truncation from ordinary trilinear interpolation (.75 vs1.25),
  verifies unused fourth byte, upper clamp and malformed spans atomically.
  7ASan/UBSan tests PASS; OpenOrbis static archive builds. Report local at
  artifacts/grid-sample-oracle.json. No executable PKG or physical PS4 proof.
- Next original46bd6c..46becb: gains globals4f7508/0c/10, intensity extrema
  5d31f0/5d31f4, optional dynamic service4ce3c0 and contribution5d2b40/44/48,
  sequential cross-channel saturation. Flag0 still adds cached contribution;
  do not silently substitute zero or call this full lighting yet. Scene
  loading/world integration and script201 remain unfinished.

- Added messiah_3dx_grid_light, full46b630 arithmetic around grid_sample.
  Explicit LightState gains/cached contribution/maximum/last_below_maximum;
  per-channel gain float stores, third product extended during intensity sum.
  last_below_maximum compares against old maximum (not running minimum).
  Optional refresh callback corresponds4ce3c0(context,0,position,out,radius);
  missing requested service errors, refresh0 retains cached contribution.
  Sequential overflow>255 subtracts excess from other channels, with original
  extended-vs-stored precision; no lower clamp. Native failure atomic state
  and output, service external side effects caller-staged. Nonfinite rejected.
- check_grid_sample.py --lighting PASS8192 completeoriginal46b630 with only
  dynamic4ce3c0 hooked, 4096 refresh calls with argument checking; floatoutputs,
  cached contributions and both extrema byte-exact. Original sampling-only
  mode PASS8192 too. Local artifacts/grid-light-oracle.json. Unit refresh
  failure/missing-service atomic, cached usage, negative output and unusual
  extrema PASS. All7ASan/UBSan tests and PS4staticarchive build PASS.
- Actual4ce3c0 is NOT implemented: calls4ce2d0(context,arg2,position,radius)
  for count/selection,421060(context,position,stackpoint,context+b0) transform,
  clears two float3 accumulators at stackpoint+0c/+1c, then4ce500(point,0,count).
  Adds accumulators channelwise then clamps each0..255. 4ce500 iterates pointer
  array7feb7c, flags+4 bit1 branches; spatial/light fields include+ac,+cc/+d0,
  +d8,+18c/+190. Next decode selection/accumulation and real light registry;
  callback-based verification is not dynamic-light backend or live gameplay.
  Runtime/world/script201 still pending; no PS4 executable/PKG/hardware proof.

- Added native/light.c + messiah_light.h: messiah_light_select extracts pure
  owner/range/order predicate from4ce2d0. Ordered LightBounds array replaces
  original linked pointers; owner0 on either side wildcard. Strict extended
  (light.radius+query.radius)^2 > (dz^2+dy^2)+dx^2; radius sign retained.
  Returns ordered array indices, no raw pointers, rejects capacity/budget and
  invalid finite inputs without modifying outputs. Budget bounds input count;
  two passes preserve output atomicity. Does not yet mutate prepared lights.
- check_light_select.py PASS4096 cases3702 selected; completeoriginal4ce2d0
  with421060 projection,4cdf90 spotlight preparation and4248f0 log hooked.
  Selected pointer order mapped back to native indices; original preparation
  call arguments/dispatch checked too. Boundary equality excluded, owner0,
  negative radii and empty arrays included. Original list7febbc, next+1a8,
  owner+0,flags+4,position+0c,radius+18c; output7feb7c has16slots before head.
  Native capacity prevents original-style overwrite. Unit lateNaN/capacity/
  budget atomic tests PASS;7ASan/UBSan tests+PS4archivePASS. Local report
  artifacts/light-select-oracle.json. No live registry or actual dynamic light.
- Next integrate projection421060: calls467080 point transform (already
  messiah_collision_transform), camera matrix+ b0 and projection scalar+a8.
  Output point+0/4/8; if transformedz!=0 then extended scale=scalar/z,
  screenx=-x*extendedscale stored+28, scale float stored+34, screeny=y*stored
  scale stored+2c. If z==0 these three fields retain old values. Need verify
  constant807378 zero and no-hook oracle. Light destination+ a4 gives screen
  x/y at+cc/d0 and scale+d8. Flags0x10 calls4cdf90 spotlight preparation;
  otherwise0x8 accepted, otherwise log but still selects. After preparation,
  4ce500 actually accumulates. Full dynamic backend/world201 remain pending.

- Added messiah_light_project (421060 with existing467080 transform), compact
  Projection position3/screen2/scale. Camera scalar+a8, matrix+b0. Z!=0 uses
  extended scalar/z for screenX=-X*scale, then storedfloat scale for screenY.
  Z==0 retains old screen/scale bytes, including opaque old float bit patterns.
  Output failure atomic; rejects nonfinite new arithmetic/overflow.
- check_light_project.py PASS8192 no-hook full421060 including467080; allfields
  byte-exact,1024zeroZcases retain prior values. Constant807378 verified0.
  Enhanced check_light_select.py runs REAL421060/467080 during original4ce2d0,
  compares projected fields for all3598selected across4096cases. Only4cdf90
  spotlight and4248f0 log stubbed now. Shared lib needs light.c+collision_math.c
  -lm. Native projection/zeroZ/invalidmatrix/overflow atomic tests PASS;
  all7ASan/UBSan tests+OpenOrbis staticarchive PASS. Localoracle reports updated.
- Next actual accumulation4ce500..4ce86a: array7feb7c countarg3, arg2unused.
  Count0 returns without clearing accumulators; nonzero clears point+0c/10/14
  and+1c/20/24. Iterates flags+4. Bit2 chooses latter vs former accumulator.
  Bit1 branch uses screenXY distance, light+190 gate, radius+18c*scale+d8,
  lightdepth+ac gates; exact factor/rounding needs implementation/oracle.
  Otherwise squared camera-space distance (dz²+dy²)+dx² compared strict<+190,
  store distance double. Bit8 factor=1-distanceDouble*float(+194). Elsebit10
  spotlight plane tests +164/168/16c/170 and+174/178/17c/180; secondplane sum
  double; factor=1-abs(float(+184)+sum)/float(+184). Verify constants814ac4,
  814ac8/cc/ad8 before implementing. Accumulate float channel(+18/1c/20)*
  extendedfactor + existingfloat accumulator, storingeachfloat. No clamping
  until4ce3c0 adds two accumulators and clamps0..255. Need spotlightprep4cdf90
  and actualruntime light registry before dynamic backend complete. World/
  script201 still unfinished; no executable PKG or physical PS4 gameplay.

- Added messiah_light_accumulate, complete4ce500 arithmetic on ordered
  MessiahPreparedLight array: flags/color/projected position+screen+scale,
  radius/radius_squared/inverse_squared, two spotlight planes and extent.
  Nonzero count clears both float3 accumulators; zero count preserves prior
  bytes. Bit1 projected-screen branch takes priority, thenbit8 pointlight,
  thenbit16spotlight. Bit2 selects second accumulator. All branch-specific
  double stores/extended operations retained. No finalclamp. Failure atomic,
  finite/zeroextent validation and countbudget. Prepared records are native
  structs, no serialized/light-list pointers; preparation still separate.
- check_light_accumulate.py PASS8192 completeoriginal4ce500 with observation
  hook only (no replacement), six outputfloat bytes exact. Branch counters:
  projected-radius ratio1823; screen accum1/0=3631/3729; point6292/6264;
  spotlight772/790. Randommixedorderedlights, zero-count priorbytes tested.
  Constants814ab8/ac8/acc=0,814abc/ac4/ad8=1 verified. Unit upperradiusstrict,
  unclampednegative/>255channels, accumulatorselection, spotlightfactor,
  zeroextent/NaN/budget atomic PASS. 7ASan/UBSan tests+PS4archivePASS.
  Reportartifacts/light-accumulate-oracle.json.
- Next spotlight preparation4cdf90 (transformdirection467020 plusplane
  construction) and a native4ce3c0 path composing selection/projection/
  preparation/accumulation/finalclamp to replace grid light refresh callback.
  This requires runtime light registry inputs; no actual dynamic-scene
  integration yet. Existing scene/script201/gameplay/PS4PKG gaps remain.

- Implemented messiah_light_spotlight, full4cdf90 with existing467020 direction
  transform; preserves direction length (no normalization), ignores matrix
  translation. Inputs prepared camera-space position and extent. Plane0 norm
  d, constant=-(px+extent*dx)*dx -(py+extent*dy)*dy -(pz+extent*dz)*dz.
  Plane1 norm-d, constant=(px-extent*dx)*dx -(py-extent*dy)*(-dy)
  -(pz-extent*dz)*(-dz), extended until finalfloat stores. Only planes updated;
  finite validation/outputatomic, zero/signedextent allowed duringpreparation.
- check_light_spotlight.py8192PASS complete4cdf90+467020 NOhooks; all8plane
  floats byteexact, zero/nonunitdirections andsignedextent, unrelatedfields
  unchanged. Enhancedcheck_light_select.py4096PASS3671selected runs actual
  projection421060/467080 AND spotlight4cdf90/467020, compare native composed
  outputplanes too. Onlydiagnosticlog4248f0 stubbed. Unit unnormalizeddirection,
  translationignored, invaliddirectionatomic PASS;7ASan/UBSan+PS4archivePASS.
  Localartifacts/light-spotlight-oracle.json + updatedlight-select-oracle.json.
- Next compose native4ce3c0 evaluate path: ordered runtime light records with
  owner/position/direction and preparedcache; selectbyowner/range, project
  selectedlights, prepareflag0x10spotplanes, projectquerypoint, zero twofloat3
  accumulators, accumulate, floatadd channels thenclamp0..255. Cache updates
  matter when transformedZ==0 (screen/scale preserved), so do not silently
  discard selected projection state between calls. Caller-owned bounded
  workspace can stage prepared records+indices andcommit successfulstate.
  Original4ce3c0 arg2selector=0 fromgrid path, butselectorhandledby4ce2d0.
  Actualruntime light registry/loading still missing; game/world/script201
  andPS4PKG/hardwareplay gates unchanged.

- Added full messiah_light_evaluate corresponding4ce3c0. MessiahLight owns
  owner/position/direction plus preparedcache; radius fromprepared.radius.
  Caller-owned workspace preparedrecords+indices bounds selectedcount. Reuses
  selectionpredicate, project, spotlightifflag16, projectquery, zeroaccums,
  accumulate, storedfloat channeladdition, clamp0..255. Onsuccess commitselected
  preparedcaches andqueryprojection; preserves unselectedrecords. Failure
  leaveslights/query/out unchanged; scratchprepared/indices maychange.
- Originalqueryprojection lives in uninitializedstack at entryESP-0x54;
  zeroZ retains its screen/scale. Native requires caller-initialized workspace
  point (explicit seed), no claim those undefined originalvalues are stable.
  Lightcache projection itself persists acrosscalls, including zeroZfields.
- check_light_evaluate.py PASS4096worlds8192successivequeries,1024zero-depth,
  6638withclampedchannels. Complete4ce3c0 with REAL4ce2d0/421060/467080/
  4cdf90/467020/4ce500; onlydiagnosticlog4248f0 stubbed. Outputfloat3, all
  retainedlightprojection/planes, queryprojection byte-exact; explicitoriginal
  stackseedforzeroZ. Localartifacts/light-evaluate-oracle.json.
  Unitnegative/>255clamp, no-lightzero, successfulcachecommit, lateinvalidcolor
  rollback, capacityrollback PASS. 7ASan/UBSan tests+PS4staticarchivePASS.
- Next wire actualevaluate into gridlight refresh service and verify complete
  46b630 against original with realdynamic light callees; then locate/load
  actualruntime lightregistry7febbc (original lightowner0,flags4,pos0c,color18,
  direction11c,extent184,radius18c/radius²190/inverse194,next1a8). Current
  evaluation takes caller-providedrecords, not yet realworldloadedlights.
  Scene/world/script201 integration, gameplay, PS4executable/package/hardware
  remain unfinished; no playable-port claim.

- Added MessiahLightRefreshContext/messiah_light_refresh direct adapter for
  grid-light callback. Uses owner0 as original46b630 does; passes real camera,
  registry,budget/workspace to evaluate. Cache commits are service effects
  perexistinggrid API: caller muststage context records if enclosingtransaction
  needsrollback. No realworldregistry synthesized or silentlyemptyfallback.
- check_light_evaluate.py --grid PASS4096worlds8192queries; full46b630 + ALL
  realdynamic callees4ce3c0/4ce2d0/projection/spotlight/accumulate. No dynamic
  replacementhooks; onlylogstub plus explicitseed of undefined queryscratch
  at4ce3c0entry. Successivecached andrefresh branches, gridgains/extrema,
  finalfloatoutput, contributionglobal andlightpreparationcaches byte-exact.
  1024zero-depthqueries, localartifacts/grid-dynamic-light-oracle.json.
  Sharedoraclelib nowrequires light.c+collision_math.c+mesh3dx.c -lm.
  Unit fullgridcallback integration, owner0wildcard, cachedpath skipsinvalid
  liveinput, refreshfailure preservesgridstate/output PASS.7ASan/UBSan tests
  andPS4staticarchivePASS. No executable/package orphysicalconsole proof.
- Located actualregistryconstruction:4cdd70 allocates/zeros0x1acB, args
  owner,templateindex,position,float4input,optional direction,radius. Sets
  worldpos+0c plusbasepos+f0, float4copies+fc/+10c,direction+11c; radius+188/
  +18c,squared+190,inverse+194.4cdd50 looks up templatepointerarray7fe8b8 with
  signed index bounds against7fe938. Templatebyte5d clearsowner; flagsu32+0,
  extentfloat+62, timing+5e ->runtime19c/1a0, template+8->198, rotationparams
  +50/54/58 passed420c40 into runtime+134. Templateptr+1a4; prependlisthead
  7febbc,next+1a8. Color+18 stillzero afterconstructor; update path needed.
  Another path443ef0 allocates/copies0x1ac records from parent+17c count+84,
  prepends thenresolvesowner via47dda0. Next investigate templateformat/loading
  and update before wiring live lightregistry; don't treat constructor-only
  zero colors as working lighting. Scene/world/script201/gameplay stillopen.

- Located real light templates in CMPsection2, header[2], after44+h0*264+
  h1*516. Added messiah_cmp_lights returning borrowed103-byte-record table
  span/count, wholeCMP validation and atomicoutputs. Preserves fileorder and
  rawserializedID+4 (does not reorder byID). Templates remain originalbytes
  for constructor/update parsing; no invented defaults orlight colors.
- check_cmp_lights.py PASS32realtemplates3296bytes atoffset562340, complete
  original4b32e0+4cdcf0 with ONLYallocator/file-read hooks; each registered
  pointer's103bytes match native span. Headerreal(1954,90,32,...). Native
  prefixcounts/emptytable/nonsequentialIDs/truncatedtail/oversizedcount atomic
  PASS;7ASan/UBSan+PS4archivePASS. Localartifacts/cmp-lights-oracle.json.
  Test sharedlib cmp.c+program.c -lm. Originalloader allocates103bytes, sets
  ordinal+4 then overwrites entire103bytes fromfile, so no IDfixup occurs.
- Real templates flags predominantly8, template0flags11;19..22flags18 with
  extent300/300/300/35. Template+8 oftenfloat1 or0, +5dglobalownerbyte,+5e
  durationu32,+62extentfloat; +66lastbyte stillopaque. Otherfieldsnotdecoded.
- Found liveupdate4ce870.. (multiplebranches beyond4ceb2e): walks7febbc,
  ownerNULL orowner+16enabled/+17loaded gates; counters7fe8b0active/7fe8b4total.
  Uses runtime+1a4template. NULLtemplate at4ce8e7 jumpsback4ce8b0 without
  advancing (potential originalinfinite loop; don't copyunsafe behavior).
  Runtime+198float controlsradius behavior; non-equal-constant branch computes
  baseRadius188*(factor198+(1-factor198)*signedremaining19c/signedtotal1a0),
  storescurrentradius18c. Calls4408d0 RNG3times, uses templatefloat+0c/10/14
  andbaseposition+f0/f4/f8 for jitter. Need fullroutine/constants/color/timer/
  deletion decode, especially4ceba0 alternatebranch. Constructor4cdd70 and
  liveupdate still notimplemented; actualrecords/actorservices integration
  remains. Current lighting math verified, gameplay/world201/PS4PKG notdone.

- Added MessiahLightRuntime/messiah_light_update: one4ce870 light step with
  explicit ownereligibility,103Btemplate and shared4408d0 RNGstate. Runtime
  has baseposition/basecolor4/base_radius/factor/phase/rotation/remaining/total
  plus existinglight. Eligible updates fadingradius,3signedrandom jitter,
  sinusoidal terms, optionaldirectionrotation, radius²/inverse. Ineligible
  still decrements timer; zero persistent, decrementtozero returns expired.
  No list mutation/counters yet. Failure atomic runtime/RNG/expired.
- RNG4408d0 is NOTanimation_random_next: a=word1,b=word2,c=(a^b)+word0,
  a-=b^c;state=(c,a,b+a+c); returns signedhigh16(a). JitterXYZ=rX/rY/rZ,
  colorRGB=rY/rZ/rX, radius=rX, extent=rZ, eachscaled1/32768. Originalphase
  FSIN retained viax87 onx86(host+PS4); nonx86sinl fallback unverified. Template
  randomfields+0c..28,sinfields+30..4c,phaseincrement+2c,rotationgates+50/54/58.
  Radiusfadeuses signedremaining/total, factor1 bypassesdivision. Radius² inverse
  uses extendedsquare beforefloatround. Native rejectszeroradius/divzero.
- check_light_update.py4096PASS across32realCMPtemplates,586ineligible,
  1025expired. Complete4ce870 singlelight withREAL4408d0+467020; ONLYdeletion
  service4cdf00 hooked. Comparesposition/color/phase/direction/radius/extent/
  squared/inverse/timer/sharedRNG. Halfcases mutate rotationgates to exercise
  transform. Snapshotstep, notmulti-lightregistry proof. Local report
  artifacts/light-update-oracle.json. Nativefade/inactiveexpiry/persistent0/
  latearithmeticfailureRNGrollback/truncatedrecord PASS;7ASan/UBSan+PS4archive.
- Next constructor4cdd70 fromrealtemplates, including rotation420c40 (check
  existing camera/math implementations first), then registrytick with actual
  ownerenabled/loaded gating, stabletraversal/removal and sharedRNGorder.
  Nativeevaluate currently takescontiguous MessiahLight array; runtimearray
  haslargerstride, so integrateviaexplicitview/workspace, notunsafe casts.
  Actualscene/script-created lights, world201/gameplay/PS4PKG stillpending.

- Implemented messiah_light_init corresponding4cdd70 on resolved103Btemplate:
  zero state/cache/color/phase, ownerclearedbybyte5d, flags+0, factor+8,
  lifetime+5e, extent+62; position/baseposition, float4basecolor, optionaldir,
  base/currentradius + squared/inverse using extendedsquare. Template pointer
  andlinkedlist are intentionallyexternal; no arbitraryserializedpointer use.
  Invalidsize/nonfinite/zerooroverflowradius failsatomically.
- Implemented private420c40 rotation inside lightinit: angles *float
  0x1.921fb6p-10 (4096units/rev), original x87sin/cos anddoubleintermediates.
  Firstangle sine usesextendedproduct, remainingtriginputs double-rounded;
  threefloataxis matrices, rowtransforms reproduce420220 products Y*Z then
  X*(Y*Z), translationzero. Reusesexisting collisiontransform for exactorder.
- check_light_init.py4096PASS on32realtemplates,halfmutatedarbitraryangles,
  optiondirectionmissing1/3. Fulloriginal4cdd70 including4cdd50/420c40/420220,
  ONLYallocatorhook. Allrepresentednativefields byteexact; originalhead/next/
  templatepointer checkedseparately. No native registryinsertion claim.
  Unit constructor->update getsrealcoloronfirsttick; globalowner/defaultdir/
  identityrotation/invalidlateangle/zero-radius/truncationatomic PASS.
  7ASan/UBSan tests+PS4staticarchivePASS; artifacts/light-init-oracle.json.
- Next runtime lightregistry: templateordinal tracking with ownedruntime,
  prependinsertion, stableorderedtick, owner0/global vs realSCNenabled/loaded,
  sharedRNGorder, expirationremoval; provide safeprojection/evaluationview
  ratherthan castingruntimearray toMessiahLight*. Then wire scriptcreation
  consumers460729/46079d/460807,4c15f7/4c1a25/4c534c and modelrestoration443ef0.
  Wholeworld/script201/gameplay/PS4executable/package/hardware remain pending.

- Added MessiahLightRegistry/Entry/Owner/Tick plus messiah_light_insert/tick.
  Entry retains constructor/update runtime + templateordinal + callerissued
  stable nonzeroID. Insert validates ID/capacity/template andprepends like
  originalhead insertion. Tick validatesuniqueowner/ID tokens withbudget,
  owner0eligible elsematchingowner enabled&&loaded required; missingownererror
  notsilentlyinactive. Updates sharedRNG inlistorder, stablycompacts survivors,
  reportsvisited/eligible/removed beforedeletion. Ineligible timersstillexpire.
  Whole registry/RNG/stats committed onlyafterallupdates succeed; callerowned
  scratch maychangeonfailure. No allocation or rawpointer identities.
- check_light_registry.py1024worlds6144ticksPASS;18471visits6130removals.
  Runs real4cdd70 constructor,4ce870 updates,4cdf00 listdeletion and4408d0 RNG;
  onlyallocator/free hooks. Uses32realtemplates withshortlifetimes, varying
  ownerenabled/loaded over6ticks. Compares prepend/survivororder, allupdated
  statefields, counters andsharedRNG byteexact. Nativecapacity12 keepsoriginal
  diagnostic>16 branchoutside scope. Localartifacts/light-registry-oracle.json.
  Unit lateunresolvedowner afterglobalupdate preservesentireregistry/RNG,
  budget/capacityatomic, ineligibletimerexpiry PASS;7ASan/UBSan+PS4archivePASS.
- Next connect registry entries to lighting evaluation via caller-owned packed
  MessiahLight view/workspace andcommit preparedcaches aftersuccess (runtime
  stride differs; no casts). Then script/actor creation andSCNowners: current
  registry is tested withexplicitowner snapshots, notthe liveworldscheduler.
  Fullgameplay/world201/PS4executable/package/hardware remainunfinished.

- Connected registry to evaluation via messiah_light_registry_evaluate and
  registry_refresh gridcallback. Callerpackedlight scratch avoids invalid
  runtime-arraystride casts; evaluate inregistryorder, commitpreparedcaches
  onlyonsuccess. IDs/runtime/RNG untouched; output/query/cache failureatomic,
  scratchmaychange. Queryselection doesNOTskipineligibleowners (original
  update gating and evaluation selection differ). Registryrefresh usesowner0.
- Extended check_light_registry.py:1024worlds6144ticks AND6144full4ce3c0
  evaluations afterticks, realconstructor/update/deletion/evaluation callees,
  onlyalloc/freehooks.18694visits6202removals; RGBoutputs/preparationcaches,
  evolvingruntime/listorder/RNG exact. Owner-filtered andglobalqueries. Query
  depthnonzero; zero-depthalreadycoveredseparateevaluateoracle. Localreport
  artifacts/light-registry-oracle.json. Unit registrycallback, cachecommit,
  lateinvalidcolor rollbackofregistry/query/output andcapacity PASS;
  7ASan/UBSan+PS4archivePASS. Still explicitowner snapshots, notlivegameworld.
- Next actualscriptcreation: original460729 passesactor+234sceneowner,
  templateindex fromresolvedoperand+4, computedpositionstack,-float4colorptr,
  optionaldirectionptr andresolvedradiusfloat to4cdd70. Adjacent46079d/460807
  alternateposition paths. Templatebyte66 participates ingating4606e0 (previously
  opaque), examine fullcommanddispatch beforeimplementation. Othercallers
  4c15f7/4c1a25/4c534c appear particle/effect lighting, notyetconfirmedscriptops:
  4c15f7 uses fixedtemplate1,flags|0x20, storesnewhead at effect+18, subsequent
  callsupdateexistinglightpos/basepos/color/basecolor/radius ratherthancreate.
  Need identify actualscriptopcode/operandsemantics andruntimeengine service
  binding; world201/gameplay/PS4PKG/hardware remain pending.

- Identified scriptLight opcode30: dispatch4512b4 indexes80aedc byrawsigned
  opbyte; entry80af54 ->45ba40. Resolves descriptorop+8 selector1(position),
  op+10 selector2(color), op+2 selector4(direction), scalarfloatop+16 selector8
  radius(double). Positionanddirectionmusttype2/5. Templateindex rawu32op+4,
  selectorfloatop+12 controlsposition. NOT alloperandsarerawscalarvalues.
- Implemented messiah_light_spawn resolved-policy helper4605df..46080f:
  selector<0 explicitvector;==0 actor+18;>0 translation+24 of48Bbone index
  fromactor+10->+5c array, customintegerconversion. Missingbonearray skip,
  unsafeindexnativeerror. Allbranches gate original5bce18 !=0 ANDtemplatebyte66
  ->skip (constants80b06c/70floats0 and80b078/80/88doubles0 verified). Sceneowner
  passedfromactor+234 upstream; actualinsert callsverifiednativeconstructor.
  0created,1skipped,-1invalid,-2capacity. Registryunchangedonskip/failure.
- check_light_spawn.py4096PASS2567created1529skipped. Original4605df..45ea56
  real4cdd50template lookup, ONLY4cdd70argumentcapturehook; compare native
  registeredowner/template/position/color4/direction/radius. Syntheticresolved
  operands coverallthreeplacementpaths, subunitpositiveboneindex andmissing
  bones/globalgate. Unitbounds/skip/bonetranslation PASS;7ASan/UBSan+PS4archive.
  Localartifacts/light-spawn-oracle.json. Opcode30notyetwiredintoruntime.
- Next operandresolver/runtimebinding. Existingvector.c private resolve handles
  local/global/CallSub mapping with originalselector-dependentglobalmask;
  actor_variable_vector provides12Bpayload,type2/5. Criticalremainingquestion:
  original4cdd70 copies16Bfromcolorptr (fourthstored+108/+118), butnativeCMP
  variableloader owns12Bvectors. Investigate original variable allocation/
  initialization before inventing alpha or overreadinghostbuffer; first3color
  channelsusedbycurrentupdate/evaluation, fourthsemanticsstillunknown.
  Fullworld201/gameplay/PS4executable/package/hardware remainunfinished.

- Confirmed fourthcolor issue is original overread: actor constructor445780..
  4457f8 allocates12Bvector (existingcheck_actor_variables assertsallocation12),
  yet4cdd70 copies16Bfromcolorptr. Added messiah_script_light_decode in vector.c
  using existinglocal/global/CallSub resolver selectors1/2/4 and scalar8radius.
  Returns rawtemplateindex/selector,definedposition/color/direction3,radiusfloat.
  Rejectsmalformed/nonfinite safely, atomicoutput. No12Bvector overread.
- Added MessiahScriptLightContext/messiah_script_light_operation production
  adapter: verifiesactiveownedlocal/globalscope, usesactiveCallSubparameters,
  invokesregisteredspawnpolicy, advancescaller-IDonlyoncreation, successful
  skipreturn0. Undefinedfourthcolor initialized0 explicitly (intentional safety
  difference, notoriginalbyteparity). next_id0 signals exhaustion. Existing
  renderer/update onlyusesRGB; don't infer originalfourthcomponent semantics.
- Runtime nowdispatchestype30 through explicitlight_operation service;
  absentserviceerrors, nofakecreatedlight. Probe callbackinitialization made
  designated tokeepnewoptionalfield0; probeitself stillhasnolightcontext.
- check_script_light.py4096PASS2730parametercases, original45ba40..4605df
  REAL44db10/44d990 nohooks: threevectors/radius/index/selector. Localreport
  artifacts/script-light-oracle.json. Existingcheck_vector.py4096PASS too.
  NativeVMfixture executesactualtype30->adapter->registryinsert, validates
  position/color/direction/owner andsafealpha0; gate skip succeedswhenfull,
  capacity/missingserviceerrors, invaliddirectiontype atomic.7ASan/UBSan
  tests+PS4archivePASS. NewlightcallbackappendedtoMessiahScriptCallsABI.
- Next supplylightcontext inactualhost/worldexecution withrealtemplate span,
  actor sceneowner/boneposes/gate andregistry lifetime. Probe stillstops201
  (AIcheckfortarget): fullworld actorregistration/scheduler remainsneeded;
  don'tadvertise type30 service support as actualgameplay/PS4playability.

- Added host messiah_world_probe under MESSIAH_BUILD_SCRIPT_PROBE. Reads actual
  SCN initial states in file order, resolves every model filename with ASCII
  case-insensitive host matching (rejects ambiguous names/path separators),
  retains owned models for initial_load OR initial_spawn together until exit.
  Decodes full existing 3DX geometry and every startup model collision tree,
  reports original spawn metadata. Does NOT set loaded/enabled or claim the
  unimplemented streaming/postprocess/restore/actor backend has completed.
- Eight real SCNs PASS: 319 references resolved, eight startup models decoded;
  city1 selects scene55/S1R4 itself and spawn -570.75708,190.08728,6310.77979.
  Local artifacts/world-preflight.log. Missing model, lowercase filename,
  ambiguous case variants, truncated 3DX, invalid SCN checks PASS. First manual
  fixture used a dangling uppercase symlink; corrected fixture to actual path.
  Host build and seven ASan/UBSan regressions PASS. No native library/PS4 code
  changes in this step. Still no world actor registry,201 execution or PKG.
- Run build/native-host/messiah_world_probe media/extracted/app/pc/city1.scn
  media/extracted/app/pc/3dxprj. Next extract reusable owned world resource
  lifetime and implement verified scene postprocessing/actor registration;
  avoid declaring geometry preflight a completed original scene load.

- Traced actor creation path: InitActor451542..4515c2 resolves scene47de40 and
  creates pending SXEntity via440cf0. Original442120 traverses pending list
  5d25b8, requires scene+16enabled AND+17loaded, calls441b30 then440e10.
  New entries have +57saved-state zero, so441b30->44205a->4450e0 creates actor;
  saved entries take a different restore path. Runtime pending record is95B:
  position+0, matrix12floats+0c, serialu16+3c, actoridi32+3e, attachment+42,
  scene+46, zero+4a, kind+4e, has_scriptbyte+52, scripti32+53, saved+57,next+5b.
  Important correction: 44205f record+0c is MATRIX, not position; position is
  record+0 passed as constructor's second argument. Earlier docs ambiguous.
- Added owned MessiahPendingActors/messiah_actor_pending_create: prepend,
  caller scene token instead of raw pointer, low16serial from old32counter then
  u32increment/wrap, nullablepositionzero, angles precedence over directmatrix,
  both absent means originalzero matrix (notidentity), preserveshas_scriptbyte.
  Capacity/finite validation failureatomic; aliasedinputfromolderentries safe.
  No instantiation/restore/world activation/InitActor VM dispatch yet.
- Extracted existing original420c40 rotation from light.c to shared
  messiah_collision_rotation in collision_math.c for pending andlight creation.
  Same x87 math/precision; explicit atomic output andnullcheck. Non-x86 libm
  fallback remains unverified. check_actor_pending.py1024worlds4096creations
  PASS full440cf0 with real420c40/420220, onlyallocatorhook. Allrepresented
  fields, originalpointerlistorder andserialwrap checked. Lightinit4096PASS
  regression; sevenASan/UBSan tests+PS4staticarchivePASS. Local reports
  artifacts/actor-pending-oracle.json andlight-init-oracle.json.
- Clarified47d080 operates optional REN material data (80f790="REN",
  allocationlabel80f7c0="renmats"), notactorplacement. Actorplacement comes
  from levelscript InitActor, e.g. local Enemies/c1_sector1.spt andscene2.hxx.
  Next decode InitActor operands/branchpolicy into pending queue and connect
  scene gating thenactualactor constructor; do notassume3DXmesh isactor.
  Probe still24ops/201; gameplay,PS4executable/PKG/hardware remainopen.

- InitActor identified type2: jump80aedc[2] ->451460. Resolves angles
  descriptoru16op+8 selector2 first; actorID signedu16op+2 scalarselector4,
  convertedbyoriginalSHLD/maskedshift. Raw signed32op+4<0 takes specialplayer
  startup/restore; otherwise positiondescriptorlowu16op+4 selector1. Optional
  op+12 scene string (serializedlength withflags&0x88==0x88) ->47de40; absent
  usescurrentactor+234. Pendingconstructor kind1, has_script=(i16op+10!=0),
  script rawi32op+16. Allsuccessbranches converge4515ca: anglepayloadY -=2048
  using80b284float2048; original subtract happens AFTER constructor.
- Added messiah_script_init_actor_decode and operation adapter in vector.c,
  new MessiahScriptCalls.init_actor rawop/activeCallSub callback andtype2VM
  dispatch. Regularpath invokesownedpendingconstructor thencommitsangleY;
  namedscene requiresread-onlylookupservice; startup requiresseparateexplicit
  service (must implementactualcreate/restore, NEVER fakependingenqueue).
  Missingservices/capacity/type/nonfinite failures leavevariablesunchanged.
  Completeworld/probe still hasnoinit_actor service oractualstartupbackend.
- check_script_init_actor.py4096PASS:1024startupservice,1024namedpending,
  2730CallSub cases. Runs451460..45ea56 real44db10/44d990/440cf0/420c40;
  onlyallocator,scenelookup,immediate4450e0startupconstructor hooked. Compares
  pendingfields andbothvariabletables' vectorpayloads afterYsubtract. Startup
  constructor/saveinternals NOTverified bythisoracle. Initialhook assertion
  corrected toinspectlowbyte oforiginalbytearguments; upperstackbytesundefined.
- RealCMP inventory900type2ops:881pending/19startup,898named; allserialized
  stringlength/terminationconditions accepted. Reportslocalartifacts/
  script-init-actor-oracle.json andinit-actor-corpus.json. NativeVMfixture
  actualtype2->adapter->queue; capacity/missingstartup/missinglookup failures
  preserveangle/queue. SevenASan/UBSan+PS4staticarchivePASS.
- Next actualSCNlookup:47de40 traverses715320 andcalls47dde0 comparison;
  inspection shows CASE-SENSITIVE basenamecomparison stoppingatdot/NUL,
  returnsmatchedlength(notboolean; emptybasename0). Don'treusecase-insensitive
  hostfilename resolver as scriptlookup withouttracingloadernormalization.
  Need realworldscene registry andstartup/restoreconstructor, thenpending
  activation442120/441b30, actorregistration/201. NoPKG/hardwaregameplay.

- Implemented MessiahScnRegistry/messiah_scn_lookup: explicitownedstatearray,
  head/nextindices, budgeted linked traversal; outputtoken=index+1,0missing.
  Mirrors47de40/47dde0 case-sensitive nonemptybasenamefirstmatch, ignoresdot
  suffix, doesnotfilterloaded/enabled. Malformedunterminatedentry/badindex
  failsatomic; cycles exhaustbudget. Index tokens independentofserializedID.
  Adapter signature plugs directly into InitActor.scene_lookup.
- Worldprobe now keeps contiguous ownedSCNstates alongsidepreparedmodels and
  usesregistrylookup toverifyeachmodel's scene token. EightSCNs/319lookupsPASS.
  NativeInitActor test usesactualSCNlookup andqueuesactorforunloadedscene;
  it doesnotactivate scene. Unitduplicates/reorderedlinks/case/suffix/budget/
  cycle/malformedtestsPASS. SevenASan/UBSan+PS4staticarchivePASS.
- check_scn_lookup.py4096PASS2463matches, full47de40+47dde0 withNOhooks,
  shuffledrealSCNnames/syntheticduplicates/empty/dot/casevariants andrandom
  loaded/enabled flags. artifacts/scn-lookup-oracle.json. Crosscorpus CMP
  check found893of898namedInitActor ops exactbasenameamongallSCNs,0case-only,
  5unmatched; don'tnormalizecase tohideunresolvedreferences. Someoperations
  useplayerstartupandignorethename; actualperlevel execution remainsneeded.
- Next actualpendingactivation442120: traversepending inlistorder, scene!=0
  &&enabled&&loaded ->441b30 then440e10 removal; otherentriesremain. 440e10
  alwaysunlinks/freesentry;kind1additionallyfrees+57savedstateifpresent.
  Newnativeentries havenosavedstate. Needactualactorconstruction/modelposes,
  notcallbackstubsuccess, and startupglobalplayer path remainsunimplemented.
  Hostscriptprobe stillstops201; noPS4executable/PKG/hardwareproof.

- Actoractivation dependency audit: existingactor_instance_init deliberately
  omitsmodelresources;442510 is model-instance/allocation setup, NOT merely
  atransformroutine (oldwording misleading). It referencesheader+11c DCR model.
  Header542B's variablepayload containsmodelpath: BobheaderID157 points to
  PC/ACTORS/BOB/MOD/TEST/BOB.DCR (case-insensitivefilesystemresolutionneeded).
  Bobfile302054B, DCRnodecountu16+28=25, nodeoffsetu32+32=68.
- DCR load trace4421c0->442411/4424cc calls469640: file-readservice5d31c8,
  4677c0 initialscale/offsetrelocation,4679b0 geometryrelocation/rewrites,
  optional467da0 ifoptionsflags0x40,4688d0,468320,468870 unlessflags0x80.
  4226d0 earlierconstructorcall issceneportal geometry, NOTmodelresource load.
- Implemented messiah_dcr_open/prepare (dcr.c) forfirststage4677c0 only:
  boundedborrowedfile/header+partoffsettable and140Bnodespan, nocopiedpointers.
  Headerfloat+8=10*optionsscale*oldvalue, extendedintermediate->float.
  Each140Bnode scalesfloat+0/4/8 and+16..108; +136=sqrt(old)*scale.
  +12,+112..132 retainedopaque; doNOTinventbonehierarchyfieldsemantics.
  Outputnodes ownedrawrecords, headerresultseparate, immutablefilepreserved.
  Wholeoutputfailureatomic via validationpass; bounds/nonfinite/negative-square/
  capacity/outputaliaschecks. NotfullDCRformatvalidation/modelready/poseproof.
- check_dcr_prepare.py runsfull4677c0 NOhooks on90localDCRfiles1128nodes at
  sixscales0,.01,.5,1,2,-1:540PASS; header/nodebytesexactandoriginalpointer
  relocationcheckedseparately. artifacts/dcr-prepare-oracle.json. Unitlate-node
  failureatomic,truncation,overlap PASS; sevenASan/UBSan+PS4staticarchivePASS.
- Next4679b0: originalrebasesheader+24 (u32), loopsheaderbyte0 parts offsets
  at+28+i*4, part+1type,+2flags,+1csharedreference, subgroupcountbyte0 and
  subgroupoffsets+24+j*4. Subgroup+4 points torecordstream relativefilebase;
  recordcount=partbyte1*256+subgroupbyte0. Followremaining467b30..467da0 before
  nativegeometryimplementation. Actorregistrationneeds this realmodelbackend,
  so nofakependingactivation callback hasbeeninstalled.201/gameplay/PKGopen.

- Added immutable DCR geometry span APIs messiah_dcr_geometry/group. Resolve
  part/group/10B-record offsets with bounds and work budgets, optional shared
  table span, maximum nonnegative signed16 vertex index and16B vertex span.
  Count-byte swapping is sticky across parts; three corpus parts use it.
  Nodes absent means original skips vertex scanning. All negative indices
  ignored for maximum; this does NOT validate their mutation semantics.
  No shared-table rotations, vertex sign changes, or pointer writes yet.
  Outputs failure-atomic; reject output alias with input/view.
- check_dcr_geometry.py: full original4679b0, hooks ONLY logging/allocation/free
  plus read-only record-count observation. 90files/7912groups/197834records,
  270879 referenced vertex slots;224 allocations. Stream counts/offsets,
  relocated part/group/stream/vertex pointers and returned maximum all PASS.
  Report artifacts/dcr-geometry-oracle.json. Synthetic tests cover sticky state,
  work limits, truncated streams/shared tables, vertex overflow, negative indices,
  failure atomicity and aliases. Seven ASan/UBSan tests and PS4 archive PASS.
- Next implement owned geometry preparation: original4679b0 rotates shared
  eight-byte records for part+20 flag0x80, sets flags0x100/0x200, and negates
  vertex signed16 fields+10/+12/+14 for each first record index when part+2!=0.
  Repeated indices can flip repeatedly; preserve ordering. Shared search can
  read one past end in original; native needs bounded behavior. Remaining
  stages467da0/4688d0/468320/468870 and actor instance442510 still required.
  Host script still blocked at201; no gameplay/PS4 executable/PKG proof.

- Added messiah_dcr_geometry_prepare: transactional owned file copy of4679b0
  content transformations. Preserves file-relative offsets instead of pointers;
  swaps count bytes, initializes shared inline-record offset, clears empty shared
  reference, rotates shared records and sets flags0x100/0x200, performs ordered
  signed16 vertex+10/+12/+14 negations (repeated references flip repeatedly).
  Missing shared match leaves table unchanged, avoiding original one-past read.
  Reject negative first indices other than-1 when original would mutate a vertex.
  Work/capacity/alias/span failures leave caller output intact; staging malloc
  failure returns-3. Prepared bytes must NOT be passed as raw geometry input:
  count bytes already transformed. Raw source remains immutable.
- Added messiah_dcr_vertices, optional467da0 expansion: signed16 position*scale,
  u16+8*2^-14 to float+12, signed16+6 to i32+16, signed16+10/12/14 times
  original float0x38000100 (0x1.0002p-15f) to float+20/24/28. Struct32B.
  Field names weight/node/normal provisional pending skin/pose consumer trace.
- Extended geometry oracle compares ENTIRE transformed file after normalizing
  original relocated pointers,90files PASS. Also full467da0 on55node-bearing
  files at six scales:330 expansions PASS, all32B vertex bytes exact. Total554
  allocation hooks (224geometry+330vertex expansion). Original source unchanged.
  artifacts/dcr-geometry-oracle.json. Boundary tests cover late staged failure,
  shared missing match/zero count, ordered flips incl-32768/-1, output alias,
  capacity/budget, expansion overflow/nonfinite/span failures. SevenASan/UBSan
  tests and PS4 staticarchive PASS. No actualmodel rendering/gameplay proof.
- Next4688d0 model materials: accepts filename,DCR,options, builds basename
  by scanning '.', creates24B material records atpart+32 and accessesoptions
  +0xf2 in0x80 branch; multi-part0x80 branch fatal inoriginal. Need fulltrace.
  Then468320/468870 and442510 instance allocation remain. Host VMstill201.

- Implemented messiah_dcr_material_cache for4688d0 cached material path:
  fileu16 texturecount, then14B per DCRpart (x,y,width,height,texture index,
  source width/height), then24B pertexture descriptor. Texture width/height
  fromdescriptor+0/+2; serialized pointers ignored. Pixel depth comes from
  options+2, NOT descriptor+4 (realcache descriptors stillsay24!). For8-bit,
  eachtexture has768B RGB palette thenwidth*height indices;16-bit haspacked
  width*height*2 pixels. Reader borrowedimmutablefile, caller-owned descriptors,
  fullvalidation beforeoutput, capacities/alias/index/span/exact-length checks.
- check_dcr_material.py runs FULL4688d0 cached8-bit route with only alloc/free
  andfilesystem services hooked; palettecallback5d31b8 disabled. All12 real
  .000max/.000min files PASS,60part mappings,36textures,2359296pixel indices.
  Compares generatedfilename (options+12 quality1max/2med/3min),14B part records,
  actualpart+32 materialpointer mapping, width/height, palette/pixel bytes.
  Localartifacts/dcr-material-oracle.json. Synthetic16bit/unit malformed/alias/
  capacity/empty tests PASS. SevenASan/UBSan+PS4staticarchivePASS.
- Material cache branch468fc4 requiresoptionsflags0x200 andfileexists callback;
  reads count intooptions+8, partrects intooptions+14, alloc24B materialarray,
  maps part+32=materialarray+24*part.texture. The RGB palette path freespalette
  after optionalcallback; oracle free isnoop so can compare original bytes.
  Native retains borrowedpalette bytes forfuture renderer. No GPUupload proof.
- Uncached468a7a loads basename.001 onwards via465bc0->465af0. Numbered files
  are image headers:widthu16+12,heightu16+14,depthbyte16. Bob.001=512x212x24,
  actual325676B (=18+512*212*3+26footer). Original465af0 dispatch24->465880
  (BGR->RGB and verticalreverse),8->465950 (palette conversion+indices).
  Stillneed image decoder, atlas packing/resizing467eb0 andUV/math468320,
  then468870/442510 modelinstances. Cache support doesnotcomplete4688d0.
  No modelrendering/actoractivation/201/gameplay/PS4executable/PKG proof.

- Added messiah_dcr_image_open/decode fornumbered actor textures465af0:
  fixed18Bheader widthu16+12,heightu16+14,depthbyte16;24bitBGR payload or
  8bitindices after768B BGRpalette. OutputRGB24/indices vertically reversed,
  palette converted256RGB555words for8bit. Mirrorsoriginalfixedlayout, NOT
  generalTGA (originalignoresID/origin/compressionflags). Footerbytes allowed.
  Borrowedimmutableinput, boundedspans/capacity/aliases, failureatomicoutputs.
- check_dcr_image.py full465af0/465880/465950 withONLYallocationhook:
  302realnumberedfiles(all24bit) +12synthetic8/24bit odd/even/thin images,
  314PASS,44626735pixels,6syntheticpalettes. Allmetadata/pixels/palettebytes
  exact. artifacts/dcr-image-oracle.json. Boundarytests truncation/nonfinite
  viewmetadata/unsupporteddepth/zeroextent/capacity/outputalias PASS; seven
  ASan/UBSan tests andPS4staticarchivePASS. NoGPUupload/modelrendering proof.
- Local filename audit:340parts across90DCRs;302numberedtextures found,
  38missing under naive basename.001 naming. Many singlepartweapon/halo files
  likely useoptions0x80 materialreuse; domina/talk/talk2 has6missing, rat1.
  Needtraceactualoptions/resources; doNOTsilentlysubstituteplaceholdertextures.
  Next atlaspacking/resizing467eb0 +4688d0 fallback options/UVmapping,
  then468320/468870 and442510 modelinstances. HostVMstill201, noPKG/gameplay.

- Implemented messiah_dcr_uv_prepare for FULL468320 +4676d0: transactional
  bytecopy of geometry_prepare output, materialpart rectangles, flags,budget.
  Keepsrelativeoffsets, immutableinput. Flags0x400 overrides width/height256.
  Partflags!=0: U=byteU*width/256+x; V=byteV/( (source_height-1)/height+0.001 )+y.
  Partflags==0: U same; V from(groupu16+2+1)/16384*(height-1)+0.5+y,
  exceptlastgroup usesheight-1+y. Customoriginaldouble->int->byte truncation.
  Groupu16+2 becomeswidth+x. Sharedtablebyte1=width+x-1; sharedrecordUV
  BOTH scale bywidth/256 withx/y offsets (notheight forV). Order preserved.
  Zeroextents/badspans/alias/work/capacity rejected; no partialdestination.
- Extended geometryoracle runs FULL468320/4676d0 NOhooks afteroriginal4679b0,
  compareswholefile afterpointer normalization.90DCRfiles*2syntheticrect/flag
  cases plus12realcache rectangles =192PASS. Existing90geometry/330vertex
  expansion comparisons remainPASS. artifacts/dcr-geometry-oracle.json.
  Unit explicit-V/group-row/shared-UV/0x400/latefailure/budget/zeroextent/alias
  PASS. SevenASan/UBSan tests andPS4staticarchivePASS.
- 468870 ismaterialfinalization: ifoptionsflags0x80 return; otherwise loop
  optionsu16+8 materials fromfirstpart+32 contiguous24B, copyoptionsu16+10
  intomaterialu16+6, calloptional5d31b0 uploadcallback. Notposeevaluation.
  Need actualGPUbackend callback, notstubsuccess. Next missinguncachedmaterial
  pipeline atlaspacking/resizing467eb0/4688d0, then442510 instanceallocation
  andmodelpose/renderconsumer. Cache-backed modelresources nowhaveverified
  geometry,vertexexpansion,materialdescriptors/images,UVstage butnotassembled
  intoownedruntime model yet. HostVMstill201, noPS4executable/PKG/gameplay.

- Added owned cache-backed MessiahModel resource in messiah_dcr_model.h/
  dcr_model.c (existing messiah_model.h/model.c remain ModelAmbient state).
  create_cached composes4677c0 node/header scaling ->4679b0 geometry ->optional
  flags0x40 vertex expansion ->cached material descriptors ->468320 UV rewrite.
  Geometry/cache/groups/parts/textures/optionalvertices independently owned;
  all source buffers can be released. Exposes const MessiahModelView with
  node span, post-loader group spans, material rectangles andtexture offsets.
  Header/nodes scaled in owned geometry bytes; counts captured AFTER rewrites,
  not by reinterpreting preparedfile asraw DCR. material_flags retained forlater
  GPU finalization. Work budget perstage, failure leaves caller model pointer
  unchanged andcleansstaging. flags0x80 reuse rejected: notimplemented.
- Added host messiah_model_probe MODEL.dcr MATERIAL.000max. Explicitcache,
  scale1/depth8/flags0x40, loads thenoverwrites/frees inputbuffers beforeusing
  resource, reports counts/checksum. All12localcache combinations PASS under
  hostsanitizers; artifacts/model-preflight.log. Bob25nodes/265groups/9287records/
  12419vertexslots/7maxtextures or1mintexture. No pose/render proof.
- Lifecycle tests cover two independentmodels withsameinputs, different scales/
  UVflags, expansion on/off, destroyingone leavesother valid, immutableinput,
  callerinput destruction, malformedcache/NAN/budget failure preservesexisting
  model, NULL destroy/get. SevenASan/UBSan tests andPS4staticarchivePASS.
- Next integrate actualmodelinstance442510/pose data consumption andcachedBob
  rendering; uncachedmaterial atlaspacking/resizing467eb0 remainsneeded for
  completeactor coverage. This isresourceassembly only, notpendingactivation,
  startup/restore, animation/renderloop orGPUupload. HostVMstill201. NoPKG.

- Added messiah_model_instance.h/model_instance.c: owned per-instance portion
  of442510, borrowing MessiahModel resource (mustoutlive instance). Defaults
  flags0x25,channelmask0xffff,opacity255,fourfactors1,16Bauxzero. Privatebuffers
  skipped only actorflags0x20 ANDmodelnodecount0. Otherwise headercapacity
  isquality-selectedu16atheader+0x3c;0 defaults vectors19000,records15200,
  indices11400. Nonzero: vectors=trunc(double(header*double1.2)), records=
  trunc(double(vectors*double0.8)), indices=trunc(double(vectors*double0.6)).
  Buffers sizes records*84,vectors*12,indices*16,vectors*6. Bufferflags both
  0x400000; u16limits wrap separatelyfromactualallocationcapacities. Private
  memorylimit, stagedfailurecleanup, no calleroutput change onfailure.
- check_model_instance.py full442510, ONLYallocator/log hooks. Originalshared
  renderer workspace pre-reserved (capacity100000), globalfallbackmesh already
  exists; intentionally tests privatepath, NOTshared/globalallocationpaths.
  512casesPASS (128skips),extreme/randomu16 capacities andnode/actorflags.
  Comparesall160Bnonpointerstate, originalsymbolicactor/modelbindings,16Baux,
  privateallocation sizes,bufferflags,u16limits. Nativeonlystoresmodelbinding;
  actor/transformbindings remainforactualworldintegration. Reportlocal
  artifacts/model-instance-oracle.json. SevenASan/UBSan+PS4staticarchivePASS.
- Unitlifetime tests: instances share resource buthaveindependentprivatebuffers,
  failedconstructionpreservesexistingpointer,state/bufferssurviveotherinstance
  deletion, skipbranch,default/customlimits, NULLcleanup. model_probe nowcreates
  oneprivateinstance(defaultcapacity explicitlylabelled) perownedmodel;all12
  localcache combinationsPASS. Noanimation/pose/draw implied.
- Remaining442510 sharedworkspace:5d31e8 grow-only records*84 withcapacity
  5d31ec; globalfallbackmesh5ce2fc createdonce with qualitybase18400/13500/5100
  (quality0/1/other),records=trunc(base*.8),indices=trunc(base*.6), fourbuffers.
  Needactualrenderer context owningthese ortraceconsumer toreplace safely.
  Next modelconsumer/pose path, actor-transformbindings andcachedBobrendering;
  uncachedatlaspacking remains. HostVM201/noPS4executable/PKG/gameplay proof.

- Added pose.c/messiah_pose.h mathprimitives467440 quaternion->48B matrix,
  4670e0 local*parent affinecompose. Matrix3x3 row-major plusXYZ translation.
  Quaternionnorm order((w*w+z*z)+x*x)+y*y; scale2/norm. Originalspills w*(x*scale)
  todouble, otherproducts extended; reproducedexplicitly. Compose accumulates
  z-product theny thenx, addsparenttranslation onlylastrow. Outputs staged,
  allowinput/outputalias, rejectzeroquaternion/nonfinite/overflow atomically.
- check_pose_math.py full467440/4670e0 NOhooks:8198cases eachPASS, all48bytes
  exact. Randomquaternions, basisaxes, tiny/largefinite inputs; arbitraryaffine
  matrices include translation. artifacts/pose-math-oracle.json. Unitknown
  quarterturn/translation/order/alias/zeronorm/NAN/overflow PASS. SevenASan/
  UBSan tests+PS4staticarchivePASS. Notcompletepose/blending/skinning.
- Locatedactualskeletalconsumer4699e0. Modelinstance+8 DCR ->+32 nodes;
  instance+0c/+10 animationresources, +34 packedframe/fraction (high16 frame,
  low16 fraction), +5c posearray. Calls467220 quaternioninterpolation then
  467440 rotationmatrix. Nonroot DCRnode+0/+4/+8 translation is inserted into
  localmatrix, nodeu16+12 parentindex selects48B parentmatrix;4670e0 composes.
  Extra linkedtransform branch changescompositionorder; root branch handles
  animatedtranslation separately (46a1e0 onwards), so doNOT assume staticroot.
- Nodeparent corpus audit:55node-bearingDCRs,1128nodes,55roots(index0xffff),
  everyotherparent strictlyprecedesnode. Thus+12 isnowconfirmedparentindex,
  earlieropaquehandling retainedbytescorrectly. Needfull4699e0 rootmotion,
  interpolation/linkedtransforms andpostpose stages beforecallingposecomplete.
  Next467220 interpolation, thenassembleactualframepose andskin/renderBob.
  HostVMstill201, noPS4executable/PKG/gameplay proof.

- Added messiah_pose_interpolate for467220. Dot accumulation w,z,x,y inextended
  precision; negative dot flipssecondquaternion. If1-abs(dot)>double1e-5 use
  sphericalweights viax87sqrt/fpatan/fsin, originaldouble spills onangle,
  reciprocal sine andfirstweight; otherwise linearweights. No normalization
  orfractionclamping; finite extrapolation andzero inputs followoriginal.
  Outputs staged/failureatomic/alias-safe. x86 exacttrig; nonx86 libm fallback
  notbitwiseverified. Finite dot aftersignflip>=0 meansoriginalnear-antipodal
  fallback46739b unreachable; itsNaN-onlybehavior deliberatelyrejected.
- Extended poseoracle full467220 NOhooks:32792PASS, all16Boutputs exact.
  Includes adjacentfloatdotvalues straddling1e-5 threshold, identical/opposite
  signs, unnormalizedlarge-dotinputs, zeroquaternions, endpoints/interior/
  extrapolation. Existing8198quaternion+8198compose casesremainPASS.
  artifacts/pose-math-oracle.json. Unitantipodal/knownmidpoint/alias/NAN/INF/
  zero/extrapolation checksPASS; sevenASan/UBSan+PS4staticarchivePASS.
- Important4699e0 callsite:467220 at469c03 blendsfirst/second animationstreams
  withinstance+3c blendweight whensecondanimationpresent. Withoutsecond it
  calls467440 directly at46a4f0. DoNOTassume thishelperalone implementsframe
  time interpolation. Needtracehowfirststreamquaternionarray atstack+138 is
  sampled/prepared, thenrootmotion andlinkedtransform/postposebranches.
  Poseevaluation/modelrendering/actorworldregistration remainincomplete;
  noPS4executable/PKG/gameplay proof. Goal remainsactive.

- Added messiah_pose_frame: original4699e0 frame selection and46a1e0 root
  translation. High16 row clamps by field0 (duration), not track_count; low16
  fraction remains active on that evaluation even when stored frame clears it.
  Final frame extrapolates current + (row1-row0), blended by original fraction.
  Node quaternion remains whole-row sample; interpolation is between streams.
  Requires >=2 rows; original single-row overread deliberately unsupported.
  Outputs staged on failure; output must not overlap borrowed input storage.
- tools/check_pose_frame.py:2048 cases PASS (1023clamped,1433last-frame), exact
  packedframe/root bytes against two original instruction blocks, no hooks.
  NOT a complete4699e0 oracle. Native tests cover concatenated part boundary,
  final extrapolation, clamp fraction then next evaluation, malformed later
  row, zero/oversize duration, single-row rejection and failure atomicity.
  Seven ASan/UBSan tests and PS4 staticarchive build PASS.
- Local pose-frame-inventory.json:1076 resources/67803 rows,12single-row,
  no zero duration or duration exceeding rows;8 duration differs from rows.
  Therefore do not equate field0 with row count. Need resolve single-row
  original consumer behavior before enabling those resources in full poses.
  Next full skeletal evaluator/root delta/actorheight/linked transforms and
  model rendering. World startup still incomplete; no PS4 executable/PKG or
  gameplay proof. Goal remains active.

- Added messiah_pose_evaluate and MessiahPoseState, assembling unlinked4699e0
  skeletal path: whole-row quaternion samples, optional stream blending,
  actor height using each stream scale/runtime flags, first-frame delta
  suppression, root history, frameheight, root world composition, child-parent
  composition, optional viewposes. Preserves original rounded worldY add/sub
  drift. Second row >=duration resets0. Input nodes are prepared140B DCR nodes.
  Requires root at0 and parent-before-child; rejects boundsflag0x10000.
  Linked overrides are not represented yet; no skinning/actor registration.
  Staged state+pose outputs, allocation bounded by memory_limit; disjoint
  input/output contract. Counts/spans/parents/nonfinite/results checked.
- tools/check_pose_evaluate.py executes COMPLETE original4699e0 without hooks:
  1024 synthetic cases PASS byte-for-byte on all world/view matrices, world
  matrix side effects, delta/root history, actorheight/frameheight, flags and
  both frame cursors. Random1..8nodes, parent trees, single/blended streams,
  firsttick and viewflags independent, animationflags0x80, both scales,
  clamped/fractional frames. Excludes linked overrides and bounds branches.
  Local report artifacts/pose-evaluate-oracle.json.
- Native tests verify two-node world/view output, firsttick suppression then
  delta, memory budget, self-parent, invalid later quaternion, view/capacity,
  unsupportedbounds and atomic failure. SevenASan/UBSan andPS4staticarchive
  PASS. Next run realBob animation/model corpus, implement missing overrides
  andbounds, trace vertex skinning andconnect renderer. Host world startup
  remains incomplete; no PS4 executable/PKG or gameplay proof.

- model_probe optional archive/prefix arguments now run owned prepared model
  nodes through actual sequence decoding and stateful pose evaluation. Command:
  build/native-host/messiah_model_probe
    media/extracted/app/pc/actors/bob/Mod/Test/bob.dcr
    media/extracted/app/pc/actors/bob/Mod/Test/BOB.000max
    media/extracted/app/pc/anim.idx media/extracted/app/pc/anim.dta
    'PC\ACTORS\BOB\'
  (join command lines). Exact case-sensitive prefix; identityworld, scale1,
  runtimeflags0 explicit, each integer/half frame including clampend; first
  delta suppressed, history retained. 100matched,99evaluated,1single-row
  unsupported,11040poses PASS ASan/UBSan, matrixhash d5a6120a99096e19.
  Bob still25nodes/7textures/12419vertexslots. No skinning/drawing implied.
- check_pose_evaluate.py --bob-pc media/extracted/app/pc uses local actualBob
  translations/hierarchy and99archive animations. All396casesPASS vs COMPLETE
  original4699e0 nohooks: first/middle/last/clamped fractionalframes plus random
  paired animation blends, scales, world/view matrices andruntimeflags. Local
  pose-bob-oracle.json. Single-rowresource explicitlyexcluded. Node translations
  use rawDCR atscale1 (equivalent to prepared); unused boundsfields unexamined.
  Expanded oracle arenas separate25nodes/fullanimationtables to avoid overlap.
  Synthetic1024cases stillPASS; sevennative sanitizer testsPASS. Only hostprobe
  andoracle changed this turn; PS4library unchanged from previous verifiedbuild.
- Next skinning/renderer consumer tracing. 46d758 calls4699e0; optionalglobal
  callback5d31a8 then receives actor/modelinstance/worldposes/viewposes at46d77b.
  Caller computes first scale=modelheader+8 / animationfield4(float at+4),
  second analogously. Need mapcallback/actualvertexconsumer, not assume simple
  one-bone skinning from provisional vertex fields. No PS4 executable/PKG or
  gameplay proof; goal remainsactive.

- Added messiah_skin_record (skin.c/messiah_skin.h), original46a820 weighted
  and46a8e0 unweighted deformation. Prepared10B record first3signed16 values
  reference expanded32B vertex slots, NOT triangle corners. Each slot node+16
  selects48B pose; position XYZ transforms z,y,x then translation, timesweight
  +12, adds to result, rounds each contribution tofloat. Up to3 contributions;
  optional -1 skips, first must be valid. No weight normalization/clamping.
  Unweighted ignores extra references/weight, first transformedposition only.
  byteUV+6/+7 become floatUV. Normal/shading fields untouched byoriginal.
  Bounded indices/node ids, finite usedinputs/results, stagedfailureatomicoutput.
- tools/check_skin_record.py COMPLETE46a820/46a8e0, nohooks:8192casesPASS exact
  XYZ/UV, verifies untouchedoriginal84Brecord fields. Negative/zero/>1weights,
  missing/repeated influences, randomaffinematrices. Native boundarytests
  failureatomic/index/node/nonfinite/ignoredweight PASS. SevenASan/UBSan tests
  andPS4staticarchive PASS. Local artifacts/skin-record-oracle.json.
- Runtime selection at46d61a: instanceflags0x200 selects unweighted46a8e0,
  elseweighted46a820, storedglobal5d319c. Previous5d31a8 callback isNULL inPE,
  onlyone directaddressreference; do not assume it isvertexconsumer.
- model_probe now additionally skins all9287records atfirstpose ofeach99Bob
  animations:919413pointsPASS ASan/UBSan; all11040poses stillPASS unchangedhash.
  Explicitweighted probe route; no normals/topology/draw. Evidence local
  artifacts/bob-model-pose-skin.log. Next follow5d319c callsites/record streams
  to reconstruct surface topology, normals/materials andrender realBob.
  No PS4 executable/PKG/gameplay proof; goal remainsactive.

- Added topology.c/messiah_topology.h: original46a940 cyclic equal-row joining
  and46a9f0 explicit unsigned16 triangle triples. Rows output previous[0,n),
  current[n,2n); closingpair first(0,n,n-1),(n,2n-1,n-1), then eachquad
  (i,i+1,n+i),(n+i,i+1,n+i+1). Retainsdegenerates. Explicittable preserves
  callbackwinding; packedrenderer470cc9 writes differentinternalorder.
  Bounds/capacity/indexchecks, failureatomic, zeroexplicittriangles accepted.
- tools/check_topology.py COMPLETE46a940/46a9f0:513cases/98688trianglesPASS.
  Onlytriangle submissioncallback4fd9e0 replaced with pointercapture; validates
  everytriangle order againstnative indices. Rowcounts1..256, explicit0..256,
  fullu16references. SevenASan/UBSan tests+PS4staticarchivePASS. Reportlocal
  artifacts/topology-oracle.json. No LOD/clipping/seams/rendering implied.
- Important fieldmeaning: partu16+2 previouslycalledpart_flags is explicit
  trianglecount; part+24 offset points to6B unsigned16triples whennonzero.
  Existing rawfieldname retained toavoid premature widespreadrename; prior
  nonzero branchbehavior remainscorrect. Bobpart6:76triangles/72points,
  tableoffset99870,maxindex71. Other6parts usecyclicrow surfaces.
- Local bob-topology-inventory.json: part0 32groups varying22..48points;
  part2 88groups varying44..51; parts1,3,4,5 each36groups/26points; part6one
  group72points. ThusdoNOT naivelyjoin unequaloriginalrows. Needtrace original
  resampling/LOD fractionalrowprogress andsharedseams in46fe..4710 code.
  470c19 invokes46a940,470c6f46bf50 packed path;470c74+ explicitindices.
  Global5d319c skin calls46ffb1/470764/470841/47092f withinthisproducer.
  Next reconstruct unequal-row selection/resampling, thenrenderBob. NoPS4
  executable/PKG/gameplay proof; goalremainsactive.

- Corrected next-step hypothesis: packed mesh producer46bf50 compares byteU
  (+6) in two10Brecord streams at46c19a; testsrecordflag+8 bits0x60 and0x100,
  advances streams andemits12Btrianglerecords. Unequalrows areNOTnecessarily
  resampled/interpolated toequalcounts. Needtracecomplete46bf50 beforeassuming
  topology. Previous46a940 equal-row callbackpath alone cannotrenderallBob.
- Added messiah_topology_next_row, complete46bed0 positive16.16 cursor path.
  next=current+instance.step(+58). Unlessinstanceflags0x100, scanrows strictly
  between current integerrow andnext integerrow, stoppingbefore end integerrow.
  Firstgroupflagbit0 forcesnext=row<<16; skippedgroups clearbit1. End limits
  scanning, NOT returnedcursor. Rejectoverflow/zero step/missingflagspan before
  writes, outputsdisjoint. Originalallows pathologicalsignedvalues; APIrejects.
- tools/check_topology_rows.py COMPLETE46bed0 nohooks:4096casesPASS returncursor
  andall64groupflags. Randomfractionalcurrent/step/end,instancebits andgroup
  flags. Localartifacts/topology-row-oracle.json. Nativeboundarytests pinnedrow,
  bypass,NULLunusedflags,shortarrayatomicity,overflow,zerostep,end-not-clamp PASS.
  SevenASan/UBSantests+PS4staticarchivePASS.
- 46fe71 producerloop selects group=(cursor>>16), sets groupflagbit1, reads
  16.16recordcount. Row stepping calls46bed0 at470dc2; handles finalrow
  explicitly46fe83..46fec8. Per-record cursor step isinstance+54 exceptexplicit
  trianglepartsforce65536; ifcount/step<3 usecount/3+1. Dynamicselection marks
  recordbit0x100 for emittedpoints. 470c6f invokes46bf50(material,currentrecords,
  previousrecords,current_count16.16,previous_count,previous_emittedcount).
  Next decode46bf50 streammerge andrecordmarking, realBob rendering stillpending.
  NoPS4executable/PKG/gameplayproof; goalremainsactive.

- Added messiah_topology_join/MessiahPackedTriangle for46bf50 two cyclicrecord
  streams. Preserves threeu16indices, runflags andmaterialtoken (12B). Selects
  pointsmarked0x100, comparesUbyte+6, record0x60flags inspectnextrecord tochange
  advancechoice. Reproduceswrap endpoints/duplicateclosingpoints andrunflags
  0xc000 vs0x4000 plusremainingcount. No resamplingneeded inthispackedpath.
  API previousselectedpoints(+closing) precedecurrentpoints(+closing), zero
  indexbase. Bothstreamsrequire10Btrailinglookahead; caller suppliesactualbytes.
  Boundediterations/storage, rejectsno-selectedrows, returnsatomicfailure.
  Temp/outputcapacity previous_count+current_count+2, caller memorybudget.
- tools/check_topology_join.py COMPLETE46bf50 NOhooks:2029terminating cases,
  91056trianglesPASS all12Brecords, immutableinputs, originalcounter/baseupdates.
  RandomsortedU, unequal1..64rows, sparse0x100,0x60markers, firstpointselected,
  zero trailinglookahead. 19additionalrandomcases hit200000instructionbound in
  ORIGINAL, excludedfromequivalence; nativeboundedfailure andunchangedoutputs
  verifiedforthem. DoNOTcall these successfuloriginalruns or proveninfinite.
  Localartifacts/topology-join-oracle.json. SevenASan/UBSan+PS4staticarchivePASS.
- model_probe now joins actualpreparedBob adjacentrows withallpointsselected,
  preservingactualfollowing10Blookahead:258pairs/18030triangles PASS ASan/UBSan,
  allindices withinselectedrows+closingpoints. Explicit76trianglepart excluded
  fromrowjoin (useindexedAPI). Pose11040 andskin919413 checksremainPASS.
  Localartifacts/bob-model-pose-skin-join.log. No sharedseamoverride/caps/draw.
- Next assemble ownedrenderablemesh fromposes,skinpoints,duplicateclosingUVs,
  packedjoinindices/explicitindices andmaterials. Needconfirmpackedindexwinding
  atconsumer, seamoverrides/caps frompartflags, andnormal/shadingintegration.
  Single-rowanimation stillunsupported. NoPS4executable/PKG/gameplayproof;
  goalremainsactive.

- Added owned MessiahModelMesh/model_mesh.c combining ownedmodel, poses,
  skinpoints, cyclicjoins, explicittriangles andoptionalpart-endfans. Points
  ownXYZ/cachepixelUV; triangleindices32bit andpartid preserve materialmapping.
  No texturecopy; caller retains/uploads materialresources separately. Inputs
  mayfree afterconstruction; staged*out, boundedtotalallocationrequests incl
  topologytemp; explicitdestroy. Currentlyexplicitpartsrequireonegroup.
- Cyclicrows appendfirstpoint withU=preparedgroupu16+2 (470b94); joinsconvert
  packedindices[0,2,1] tocallbackwinding (crosscheckedexplicitpacked470cc9 vs
  callback46a9f0). Fanspart+20 bits1/2 follow470ec7/471060, oppositeendwinding,
  includeclosingpoint. Shared-partseamoverrides/LOD/normals/lighting/GPUupload
  stillseparate andNOTclaimedcomplete. No directwhole-rendereroracle yet.
- Native lifecyclefixture validates explicitindices/materialpart, position/UV,
  failedcreatepreservesexistingmesh, memorybudget/NANfailure, meshoutlivesmodel.
  Cycliccapfixture validatesduplicatepoint/closingU andoppositefanwinding.
  SevenASan/UBSan tests+PS4staticarchivePASS.
- model_probe builds/destroys mesh forfirstpose ofall99multirowBobanimations:
  99meshesPASS, each9551points/18253triangles, allindices/partidsvalid; existing
  11040poses/919413skinpoints/258rowjoinsPASS. Localartifacts/bob-model-mesh.log.
  Next actualtexturedhostmodelrenderer andanimationpreviewusingthisAPI; examine
  seamoverrides andorientation visually plusoriginalconsumertrace. Single-row
  resource unsupported; noPS4executable/PKG/gameplayproof. Goalremainsactive.

- Added host-only messiah_model_viewer SDL2/OpenGL2.1 target underexisting
  MESSIAH_BUILD_HOST_VIEWER. See docs/MODEL_VIEWER.md for exactlocalcommand.
  Loadsownedcachemodel, exactnamedanimation, pose+mesh everytick, RGBpalette
  textureupload, perparttexturedtriangles. Orthographicfirstposebounds, yaw180,
  arrowsrotate,spacepause,escapequit; boundeddefault300frames; optionalBMP.
  Diagnostic0.5row/tick withminimum16ms interval, runtimeflags0/scale1; notgame
  timing/rootmovement. No culling/lighting/transparency/seamoverride yet.
- Built build/viewer-host/messiah_model_viewer (normalhostbuild, NOTASan).
  xvfb-run bounded1frame and300frames BBRNIDLE.SKE both exit0/OpenGLerrorfree.
  300ticks loop41rowanimation, snapshots visiblydiffer; diffbbox274,60,799,660.
  Localartifacts/bob-front-0.bmp/.png, bob-front-300.bmp/.png, bob-viewer.log.
  Inspected front/backPNG images: recognizabletexturedBob/hair/diaper/wings,
  changedlimbpose. Visiblebodyseams/gaps anddarkwingedges remain; DO NOTclaim
  visualparity. Next shared-partseamoverrides andoriginaltransparencyrules,
  thenworld/actorintegration. No lingeringmodelviewerprocess afterrun.
- Onlyhostviewer/CMake/docs changed; priorcoreASan/PS4staticlibrary gatesremain
  distinct fromthisPCGLrun. NoPS4executable/PKG/gameplayproof;goalremainsactive.

- Investigated visiblebodyseams: original471195 invokes46c6b0 for part+28 shared
  table wheninstanceflags0x1400. It emits additionalpackedtriangles/points;
  existingmeshbuilder omits thispath. Headerbyte0 selectspeerpart. Entries are
  8B:u16part,u16group,u16record,u8U,u8V. Originalresolvesownside46cf95..46d04d,
  peerside46c9a5..46ca18, skipsunselectedgroups/points(bit1/0x100), emitsnew
  packedvertex references. Firstownpoint optionallyskinsforlighting46d09b.
  Native seam triangles remainunimplemented; wingtransparency notyettraced.
- Added messiah_model_seam_reference forpreparedownedmodels: validatedentry,
  part/group/point lookup, returnsgeometryrecordoffset andseparate seamUV.
  Optionalgroupoverride affectsownerreferences only (runtimeendpointselection
  elsewhere). Outputunchanged onerror, immutableinputs. Unitfixture tests
  preparedUV/offsets, owner/group/entrybounds andatomicfailure.
- Bob rawsharedtables: owners1/2/3/4/5 counts68/96/68/70/71; peerpart0for1..3,
  peerpart2for4..5. Total373references. model_probe resolvesandskinsall373 on
  firstrealpose underASan/UBSan PASS; 99meshbuilds andexistingpose/skin/join
  corpuschecks remainPASS. Localartifacts/bob-seam-references.log.
  Sevennative sanitizer tests+PS4staticarchivePASS. No originalwhole46c6b0
  equivalenceclaim fornewhelper, no visualfix yet. Next trace46c6b0 emission/
  endpointmerge andaddseamtriangles toownedmesh, thenrepeat same300tickcapture.
  NoPS4executable/PKG/gameplayproof; goalremainsactive.

- Full-selected seam generation now integrated in owned model_mesh. New
  messiah_topology_seam orders two-part shared entries, duplicate closing points,
  callback-winding triangles, and current owner references for peer V. Mesh
  applies owner flags0x80/0x100 first/last-row overrides, peer seam UV and
  closing-header U; allocations remain budgeted and failed output atomic.
- tools/check_topology_seam.py executes complete original46c6b0 with no hooks:
  2048 cases / 133590 triangles PASS, emitted source vertices, winding/material,
  UV and closing U; alternating owner override flag. Synthetic single-group,
  all-selected fixtures: no LOD or multi-group override equivalence claim.
  Native boundary tests cover skipped unrelated entries, missing side, short
  buffer/capacity and unchanged failure output. Self-peer reference fixture now
  explicitly rejected as mesh; mesh lifetime fixture uses seam-free model.
- ASan/UBSan Bob corpus: 99 meshes now 9934 points / 18626 triangles each
  (+383 points / +373 seam triangles); artifacts/bob-seam-mesh.log.
  PC viewer bounded1/300tick runs exit0 with no GL error. Local screenshots
  artifacts/bob-seams-0.png and bob-seams-300.png inspected: abdomen slit closed,
  pose changes; dark wing edges and arm/hand appearance remain unresolved.
  Seven native tests and PS4 static archive PASS. No PS4 executable/PKG or
  physical gameplay proof. Next trace original transparency/material rules,
  investigate remaining arm geometry, then world actor/model binding.

- Traced native renderer callback registration for transparency investigation:
  4712f0 returns callback table5d319c. 472416 initializes it; +1c (5d31b8)
  is471500, which delegates palette conversion through global4fda28. Renderer
  initializer4084e0 sets state+84=404d30 at4085be (state is4fd9a4). +80=405000
  at4085cb is texture upload. This avoids guessing a black/index0 color key.
- New messiah_dcr_palette_argb in dcr.c reproduces complete404d30 RGB24 and
  RGB555 conversion to numeric0xFFRRGGBB. RGB555 is shifted, not replicated;
  bit15 ignored. Every entry including black/index0 gets alpha255. Bounds,
  capacity and overlap rejection leave output unchanged. Viewer now uploads
  RGBA via this tested conversion; this does NOT fix transparency yet.
- tools/check_dcr_palette.py: complete original404d30, allocator only stubbed,
  2048 random/zero/white cases, 524288 entries byte-exact; immutable input,
  descriptor depth32 and new pointer checked. artifacts/dcr-palette-oracle.json.
  All7 sanitizer tests and PS4 static archive PASS. Headless one-frame viewer
  exits0/noGLerror; artifacts/bob-palette-0.bmp is pixel-identical to prior
  bob-seams-0.bmp. No visual improvement claimed for this palette step.
- Next trace upload405000 ->40bb00 and actual texture descriptor flags:
  471520 uses atlas pools714510 (descriptorflag8, source depth24) or714514,
  merges atlas flags masked0x131f with descriptor flags at4715e5; conditional
  global4fda7c &&5bc100 adds0x100. Draw4648c9..464926 additionally propagates
  instance+84 flags to model textures (first material flags &~0x100 plus
  existinginstance0x2040). Thus cache flags alone do not prove final blending.
  405000 branches on GPUobject+18 flags0x208/0x800/0x100; passes upload mode
  via arguments4/6 to40bb00. Need decode this and final draw alpha/color-key
  state before implementing transparency. Bob wing cache texture6 contains
  40512 pixels at index0 RGB(0,0,0); this is asset evidence, not an alpha rule.
  No PS4 executable/PKG/hardware gameplay proof; full goal remains active.

- Color-key chain established and used in viewer from actual CMP actor:
  442350 tests header+104 bit0x10 -> loader options+10 materialflags0x80.
  468870 copies that to texturedescriptor+6. Normal draw407b47 enables
  D3DRENDERSTATE_COLORKEYENABLE(41) iff0x80 && global5bc0fc==0. Cached state
  4ea9b8 is inverse (0 means key enabled). Special bump path bypass is separate.
  40bd55 sets texture surface SetColorKey(flags8=DDCKEY_SRCBLT,low0,high0),
  constants8025c8/cc both0. Local Wine headers confirm numeric API enums.
- Prior palette alpha255 is still correct: complete425f60 indexed8->atlas16
  path4268f0 discards alpha and quantizes toRGB555. Key0 therefore includes
  source channels0..7 regardless of index. Added messiah_dcr_argb_rgb555;
  original no-hook atlas oracle2048 cases/554970 pixels PASS including padded
  rectangles and untouched destination borders/source/palette. Mipmap disabled.
- messiah_model_material_flags_from_class and normal-branch color_key_enabled
  matched original blocks8192 randomcases including state-cache suppression and
  zero/nonzero disable override; only COM API stubbed. Also captured original
  upload SetColorKey0. tools/check_model_color_key.py/check_dcr_indexed_555.py,
  local artifacts/model-color-key-oracle.json and dcr-indexed-555-oracle.json.
- model_viewer accepts optional trailing CMP path + actorID after snapshot.
  Existing validated CMP actor resolver supplies headerclass; serialized model
  path must match hostpath suffix, case/slash normalized. Bob1439 ->header157
  class0x00102010 ->flags0x80. Invalid IDs65536/junk/actor1 rejected before SDL.
  No CMP means defaultflags0 as before. RGB remains full precision; alpha0 for
  quantizedkey0, GL_ALPHA_TEST GREATER0.5 pluslinearfilter is diagnostic edge
  approximation, NOT Direct3D pixel parity. No speculative universal black key.
- Native7 ASan/UBSan tests and PS4staticarchive PASS. PC bounded1/300tick runs
  with CMP actor1439 exit0/noGLerror. Inspected bob-keyed-0.png and
  bob-keyed-300.png: opaque black wing background removed, feather silhouettes
  visible. Arm/hand appearance still unresolved. Docs command updated to use
  CMP actor flags. Next investigate arm/hand geometry vs original (possible
  caps/row endpoint behavior), then world actor/model binding; no PS4 executable,
  PKG or hardware gameplay proof. Goal remains active.


- CMP model binding preparation: messiah_actor_model_spec resolves validated
  actor/header, bounded borrowed model path, resource scale header+30 and
  material flags. Rejects empty/unterminated path, nonfinite scale and output
  aliasing with atomic failure. Does not load files or register world actors.
- Original442327 copies header+30 into loader options+ee. Bob header157 and
  evilBob158 use0.1; this differs from actor core.scale. Viewer now passes the
  CMP resource scale into owned model creation instead of hardcoded1.
- Original46d6dc..46d750 divides prepared model header+8 by animation+4 float,
  spilling extended quotient to double then float. New pose_animation_scale
  implements this separately from resource scale. Bob raw/prepared height at
  scale0.1 is534.8034057617188, matching idle reference, hence pose ratio1.
  Native rejects nonfinite/near-zero reference heights; original logs then
  divides near zero. No equivalence claim for that diagnostic path.
- tools/check_pose_scale.py executes both original blocks without hooks:
  8192 signed random height ratios byte-exact and resource-scale bit copies
  PASS (artifacts/pose-scale-oracle.json). Boundary tests cover malformed CMP,
  independent actor/resource scales and invalid ratios. Seven sanitizer tests,
  host viewer and OpenOrbis static library builds PASS.
- Final corrected bounded300-tick viewer exits0/noGLerror: resource0.1,
  animationratio1, 9934points/18626triangles/7textures/41animationrows. Local
  artifacts/bob-bound-scale-300.bmp/.png inspected; recognizable keyed Bob,
  dark arm/hand appearance unresolved. bob-resource-scale-300.bmp was an
  intermediate incorrect pose-scale experiment, NOT the final result.
- Next: connect resolved actor model specification to owned model/instance
  lifetime and world resource binding. Actor world transform, animation timing,
  full gameplay, PS4 executable/PKG and physical-console proof remain pending.


- Model-instance actor binding: CMP model spec now copies all three header
  capacities+3c/+3e/+40. Original4425d7 indexes these by global715380; menu
  433d16..433d33 cycles0..2. New model_instance_create_for_actor checks matching
  actor/header definitions and quality range, then uses actor_flags low byte
  (runtime18c) and selected capacity. Model remains borrowed and must outlive
  the private instance. No shared resource registry or world registration yet.
- CMP viewer initializes actual actor/script locals (capacity-query then owned
  allocation) and creates this instance at diagnostic quality0. Bob1439:
  34locals, headercapacity18400, records17664/vectors22080/indices13248. Cleanup
  releases private instance before resource and frees locals on all exits.
  Draw still uses separate posed mesh, not instance working buffers.
- check_model_instance.py now varies original quality selector0..2 with
  distinct header capacities. Full original442510 allocator/log-hook oracle:
  512cases PASS,128 skipped-buffer cases; shared workspace pre-reserved and
  fallback pre-existing as before. artifacts/model-instance-quality-oracle.json.
- All7 ASan/UBSan tests PASS, host viewer and PS4static archive builds PASS.
  Bounded300tick actual-Bob viewer exits0/noGLerror. bob-instance-300.bmp is
  byte-identical to bob-bound-scale-300.bmp (SHA25637cd84cf4d319ab06b3f2e69750f6bbb83cfe9af9e30cad05e6ac5d62f24ba3a).
  No visual change claimed. Next integrate actor/resource ownership into world
  registry and animation scheduling; PS4 executable/PKG/gameplay still absent.


- New native MessiahWorldActors ownership registry (world_actor.c/.h) with
  fixed capacity, stable state pointers until removal, unique nonzero u64
  handles never reused within registry, lookup/remove/destruction. Registry
  allocation and per-actor locals/private-buffer budgets are separate; models
  borrowed and released by host after actors. Not original list-order semantics.
- Spawn stages CMP actor/spec resolution, owned locals, original constructor
  position adjustment, optional AI init with caller serial, private model
  instance at explicit quality. Commits slot/handle only after all succeed;
  failure releases staged memory. No action validation/animation/pending script
  override/collision association/activation or original global counter effects.
- world_probe accepts optional CMP ACTOR_ID model.dcr cache.000max; checks model
  path suffix against CMP, loads shared model using actual scale/flags, prepares
  actor at each SCN initial_spawn 3DX point. Host chooses quality0 and serials
  starting0; Bob1439 is explicit diagnostic input, not original startup selection.
- All8 supplied SCNs passed actor preparation under ASan/UBSan; 1Bob per level,
  ai.valid1 and34locals. artifacts/world-actors-corpus.json and per-scene logs.
  City1 scene token56 (index55/S1R4), point(-570.75708,190.08728,6310.77979)
  becomes actor position(-570.75708,225.08728,6310.77979), constructor+35Y.
- Registry tests cover budget/capacity failure, stable pointers across another
  spawn, distinct quality capacities, removal, invalid/stale handles, slot reuse
  with fresh handle, failed NaN position rollback, and destruction with live
  actors. All7 sanitizer tests and PS4static archive build PASS. No rendering
  or gameplay added by this registry. Next bind action/animation state and script
  services to these owned actors, preserving verified constructor stages; PS4
  executable/PKG/physical-console gameplay remain outstanding.


- World actor current-action animation preparation now integrated. New
  messiah_world_actor_prepare_animation accepts validated CMP action entry,
  borrowed archive, explicit shared RNG and combined class. Owns group/part
  arrays and copied52-byte action record; no CMP bytes retained. Archive bytes
  must outlive actors. Allocation budget checked before arrays; selected group
  must match model node count and have a valid model/animation height ratio.
- One-time preparation rejects already-bound actor, missing action/group,
  invalid heights and failures without changing actor/RNG. Registry cleanup
  frees animation arrays along with locals and private model instance. No
  original constructor-order, time advancement or transition claim added.
- world_probe optional trailing anim.idx anim.dta seed0 seed1 seed2 loads shared
  archive/action index, looks up actual current action then selects using actor
  AI class (no linked actors) and core.flags. Seeds are explicit snapshots.
  With1,2,3 Bob1439 currentaction534 ->group0,1part,51rows,25samples,
  scale0.822774,speed52428. This is NOT manually chosen BBRNIDLE (41rows/ratio1).
- All8SCN actual-start-position preparations + animation binding PASS under
  ASan/UBSan: artifacts/world-animation-corpus.json and per-level logs. Seven
  native tests PASS and PS4static archive builds. Added rollback tests for
  budget, missing archive clip, no eligible group, zero reference height,
  repeated binding; copied record and stable group->parts ownership checked.
- Next connect selected current-action sequence to world pose/script service
  state and trace initial frame/flags/timing rather than assuming viewer's
  half-row-per-render policy. No world animation playback, complete game loop,
  PS4 executable/PKG or physical-console validation yet.


- Traced actor clock4484cc..44873f: actor+188 bit10000 skips one increment,
  then clears. Otherwise signed phase+168 plus unsigned group+8 speed goes
  through double/custom integer conversion. Signed comparison to duration<<16.
  End sets actor+180 bit8, clears state200 (constraint-release path), optional
  action+12 signed-degree rotation, clears coreflags8000000; action+28 mask
  bit8000000 exceptFFFFFFFF holds duration-1, otherwise SINGLE subtraction plus
  group+5 range_start<<16. Duration1 then sets coreflags8000000 at4489e0.
- New messiah_animation_clock_step computes local fields and explicitly emits
  ended/release_constraint/rotation_degrees. Caller must apply world matrices,
  linked constraint effects and later event processing; helper is not a full
  tick. No frame-rate or wall-clock multiplier inferred. No loop-until-in-range:
  single-wrap behavior is intentional even for adversarial speeds/durations.
- tools/check_animation_clock.py original4484cc..44873f, no hooks,8192cases PASS:
  4094ends,4088skipincrements,2069direct-linked constraint releases. Compares
  phase/state/coreflags/events, linked child's cleared state vs emitted effect.
  Zero rotation fixtures; nonzero rotation emission tested natively but matrix
  execution and missing-constraint global search remain outside oracle scope.
  Includes full u32 speeds/signed phases/u16 duration boundaries. Local report
  artifacts/animation-clock-oracle.json; shared build action_animation.c+animation.c.
- world_probe animation mode now runs an explicit zero-phase120-step local
  clock snapshot without mutating registry actor. Bob534 speed52428 yields
  phase2949024,1end,0rotations/releases (artifacts/world-clock-city1.log). This
  tests actual selected resource timing arithmetic, not scheduler cadence,
  original constructor phase or world pose playback. Existing model viewer
  still uses its diagnostic half-row/render path and is not retimed here.
- All7 ASan/UBSan tests PASS; PS4 static build PASS. Next apply clock fields to
  owned world playback with corresponding pose flags and boundary effects,
  trace eligibility/update cadence, then script services. No PS4 executable,
  package or physical-console gameplay verification yet.


- Found actual actor->model transfer4492d0: current/previous group sequences to
  instance+0c/+10, actor phase168 toinstance34, integer previousrow174 to38.
  If blend_left170>0, float(left/total172) to3c then decrementleft. Ifleft0,
  actor.previous_group178 cleared AFTER copying to instance; this update still
  binds second sequence and retains old blend. Important one-update tail.
- Added messiah_animation_pose_bind with explicit first/second group binding,
  phases/blend, countdown and delayed removal. No pose evaluation inside helper.
  Native rejects positiveleft/zerototal instead of original nonfinite divide.
  check_animation_pose_binding.py complete4492d0 nohooks8192cases PASS,
  1229expiredgroups; phase/row/blend bytes and symbolic resource pointers checked.
  artifacts/animation-binding-oracle.json. Native tests cover three-call expiry
  timeline and zero-divisor rollback.
- Confirmed animation runtime flags are group.flags (action byte3), written
  to expanded animationheader+0a at440afe. Existing check_action_animations.py
  already compares complete12-byte runtime header inclthese flags. Pose
  evaluator should receive group.flags, not hardcoded diagnostic0.
- world_probe animation mode now evaluates120 steps clock->pose_bind->pose->
  skin/mesh using actual selected group flags/height ratio and constructor
  spawn position. Explicit phase0/identityorientation/delta-suppressionfirst
  pose; no movement or registry mutation. Boundary rotations/constraintrelease
  fail explicitly rather than silently omitting required world effects.
- All8SCNs pass120steps each (960pose/mesh evaluations) underASan/UBSan;
  artifacts/world-pose-corpus.json and per-scene logs. City1:95changedposes,
  25nodes,9934points/18626triangles,clockphase2949024,1end;
  pose hash63e0536750ded5b2. No rendering/visual-parity claim for this probe.
  Seven tests and PS4static archive PASS. Next connect persistent actor pose
  and boundary effects, original initial orientation and update ordering, then
  script/world movement and renderer; no PS4 executable/PKG/hardware proof.


- Added messiah_pose_end_rotation for4485ef..4486d7: signed action+12 degrees
  multiplied by original double0.017453292519944444 then storedfloat radians;
  original420b80 Y matrix (sine double spill), original4670e0(rotation,current)
  updates orientation and last action-rotation matrix. Zero is a no-op retaining
  both matrices. Rejects overlapping outputs/nonfinite composition atomically.
- tools/check_pose_end_rotation.py executes entire stage plus both original
  math routines without hooks:4105cases incl signed16extremes,zero,arbitrary
  finite matrices/translations, both48B outputs byte-exact. Local report
  artifacts/pose-end-rotation-oracle.json. PS4libm runtime remains unverified.
- Constructor trace44540b checks suppliedmatrix; absent ->445b15 checksparent;
  absent ->445375 identity3x3 with zero translation from allocation. Parent and
  provided matrices copied in other branches; special linked-type branch can
  also forceidentity. Registry's existing standalone/no-parent spawn now owns
  this identity orientation plus last-action rotation storage. API explicitly
  excludes pending/parent matrix semantics; no inference from SCN angles.
- world_probe pose chain copies registry orientation and applies emitted end
  rotations before evaluating pose. Linked constraint release still fails until
  world service exists. Registry itself is not advanced by this snapshot.
  BobCity1 repeat has same hash63e0536750ded5b2,95changes/120steps,1end since its
  action534 has zero end rotation. No visible change claimed. All7 sanitizer
  tests and PS4static build PASS; boundary tests cover zero retention,90degrees,
  unchanged translation, overlap and nonfinite rollback.
- Next move clock/pose state into persistent owned actor updates and implement
  constraint-release links, original update ordering/root-motion/world collision.
  No PS4 executable/PKG or physical-console gameplay proof yet.


- Persistent actor pose stage implemented: MessiahWorldActor now owns playback,
  pose binding/state, node matrices/count, update count and animation events.
  prepare_animation explicitly initializes phase0/no-blend/first-delta-suppressed
  snapshot; not full original constructor/scheduler claim. Removal frees poses.
- messiah_world_actor_update_pose stages entire actor state, clocks using current
  actor state/core flags, applies end rotation, binds current/previous sequences,
  computes both height ratios and evaluates into new matrices. Commits all only
  on success and frees previous poses. Constraint release returns-4 until linked
  world service exists. Budget bounds additional output+pose scratch, excludes
  already retained assets/matrices. No position/scripts/collision/counter tick.
  No view-transform or actor.core.scale integration claimed.
- world_probe now calls persistent API120times, retaining registry state and
  poses while producing full meshes per step. All8SCNs/960evaluations under
  ASan/UBSan match each prior local snapshot pose hash byte-for-byte. Local
  artifacts/world-persistent-corpus.json and per-scene logs. City1 finalupdates120,
  phase2949024,events8,95changes,hash63e0536750ded5b2. Actor position unchanged.
- Synthetic owned-actor fixture upgraded to valid2-row/1-node animation; tests
  successful updates, budget rollback, unavailable constraint-service rollback,
  evaluator failure rollback including previously retained pose bytes, recovery,
  unchanged actor counters and cleanup of posed actors. All7tests and PS4static
  build PASS. Next integrate actual script services/constraint links/root motion
  and collision with eligible actor update ordering, then visible world rendering.
  No PS4 executable/PKG or physical-console gameplay proof yet.


- Located post-pose motion46d793..46d87e within46d5f0 (called via46fc40 before
  448a20 at461aed/461af5). animationheader+0a bit80 absent zeros deltaY;
  bit4 zeros all delta. Each local = (delta + signed action+0e/+10/+12 *
  original double0.1) + actor+150/+154/+158 velocity, thenfloat spill.
  actor.headerflags186 bit4000 skips position update, retaining delta filtering.
  Otherwise full467020 rotates using3x3 (Zterm+Yterm+Xterm extended, float spill)
  and adds to instance+48 position pointer (constructor actor+18). Matrix
  translation ignored. Outer renderer/model gates remain separate.
- New messiah_pose_root_motion reproduces that stage, atomically stages filtered
  delta and requested position. No gravity/collision. check_pose_root_motion.py
  complete46d793..46d87e+467020 without hooks8192cases PASS,4078suppressed,
  compares both delta and position byte-exact. artifacts/pose-root-motion-oracle.json.
- World actor now owns animation_velocity (original150,zero initially) and
  requested_position. Persistent pose stage calculates target after evaluation
  and commits with rest; actual position untouched until collision integration.
  Nonfinite motion rolls back state AND previous poses. Tests include+5X target
  while actualX1 remains1, flag filtering/suppression and matrixtranslationignore.
- Found461abf..461ae7 uses action-relative actor+d8 composed with orientation
  when action+6 nonzero. Existing standalone pose path lacks this transform;
  now returns-4 for such actions, preservingstate, rather than wrong target/pose.
  Constraint release also remains-4. Need implement action rotation+6 separately
  from end-rotation+12 in persistent actor service.
- City1Bob534120steps PASS, sameposehash63e0536750ded5b2. Finalrequestedposition
  equalsactual; no physical movement proof. artifacts/world-motion-city1.log.
  All7ASan/UBSantests and PS4static build PASS. Next effective action transform,
  collision response/gravity using target and original update ordering. No PS4
  executable/PKG or hardware gameplay verification yet.


- Effective model transform461aa2..461aea implemented via new
  messiah_pose_action_transform. Missing action/zero action+6 selects actor+78
  orientation; nonzero calls full4670e0(actor+d8,actor+78,actor+108) and selects
  scratch108. The action word is ONLY a gate, not an angle recomputed each tick.
  Inputs preserved, output atomic/alias-safe; invalid finite composition fails.
- Removed prior blanket-4 on action+6 from persistent update. Stores effective
  orientation and uses it for both pose.world and root-motion rotation. The
  originalorientation stays separate; end rotation still updates it and the
  stored actionrotation. This integrates transform selection, not full initial
  action-rotation setup or SpawnAction lifecycle. Future world SpawnAction must
  synchronize transition.rotation with actor.action_rotation (original d8).
- check_pose_action_transform.py complete461aa2..461aea+4670e0 nohooks8192cases
  PASS,3511direct selections; tests missingaction/zero/nonzero gates, random
  stored matrices, output bytes and unchanged inputs. Local
  artifacts/pose-action-transform-oracle.json. No PS4libm runtime claim.
- Native actor test now verifies stored90degree transform turns+5localX into
  -5worldZ requested displacement while baseorientation/actualposition remain
  unchanged. Helper tests direct null storedrotation, output/input alias and
  nonfinite rollback. All7ASan/UBSantests and PS4static build PASS.
- City1Bob repeat unchangedhash63e0536750ded5b2 and unchangedfinalrequested
  position (artifacts/world-transform-city1.log). No movement proof claimed.
  Next collision/gravity integration and world action/script lifecycle; linked
  constraint release remains explicit-4. No PS4 executable/PKG/hardware proof.

- Collision coordinate stages for ordinary positive-radius actor branch now
  available as messiah_pose_collision_prepare/finish. Original462904..4629a5
  rotates actor+1ac offset separately by current78 and previousa8 matrices,
  then adds to current18 and previous30 positions. Original462a74..462acc
  subtracts these offsets from collision response/current and saved start.
  Preserve float add/sub roundtrip of previous position: it is not an identity.
  Helpers accept full explicit vectors/matrices, ignore matrix translation,
  reject nonfinite used inputs/results atomically, support input/output alias.
  No guessed previous orientation, branch selection or automatic actor commit.
- tools/check_pose_collision_frame.py runs both original coordinate blocks,
  including full467020 without hooks, with arbitrary collision responses.
  8192 byte-exact cases PASS; 2107 previous positions changed by roundtrip.
  Includes native nonfinite rollback and alias/ignored-translation checks.
  Build oracle with cc -shared -fPIC -O2 -ffp-contract=off -I native/include
  native/src/pose.c native/src/animation.c -lm -o
  build/native-host/libpose-frame-compare.so, then pass original EXE and library
  to .tools/vm-oracle/bin/python tools/check_pose_collision_frame.py.
  All7hosttests and OpenOrbis static library build PASS.
- Next map ordinary branch4629c3..462a46 arguments to existing scene_move:
  kind0, start/end from helper, radius actor+19e, lower0, iterations5,
  optional direction NULL, mode1, actor+8 flag pointer, auxiliaryNULL;
  two final original boolean arguments still need tracing before integration.
  Original global5b1940 input is actor+194 OR0x100 when actor+18d bits0x30.
  Distinguish these from actor+8 response flags. Need preserve previousa8
  orientation at the original tick stage. Radius0 branch462ad1 and special
  shape branch462679 remain separate. Scene activation, gravity and final
  association publication461e5c are not implemented by the new helpers.
  No PS4 executable/PKG or hardware gameplay proof.

- Added messiah_world_move: ordered enabled/loaded scene registry now supports
  sphere/boundary movement with multiple response iterations, using one nearest
  contact sweep across selected scenes per iteration. Existing world_sight_ray
  delegates to this service with its original point/mode0/one-iteration contract.
  Registry validation and all iteration scene visits share a hard scene_budget;
  late query/budget failures preserve the entire movement state.
  No dynamic object preprocessing, scene cache or linked special-object effects.
- Corrected462a46 argument mapping from42a270 prologue and existing oracle:
  first explicit argument0 is NULL scene owner (all active scenes), NOT kind.
  Arguments are owner,start,end,radius,optional direction,iterations,auxiliary,
  boundary mode,flags pointer,kind,cache enable,cache force. Thus ordinary actor
  branch uses ownerNULL,feet radius,initialNULL,5iterations,auxiliaryNULL,mode1,
  actor+8 flags,kind0,cache1,force0. The previous note's lower0 was incorrectly
  identifying the optional-direction argument. Static native queries skip cache.
  Global5b1940 affects special linked objects through42a140; it is not actor+8
  response flags or a general material filter. That service remains outstanding.
- Tests: sphere across duplicate scene geometry gives a single response sequence;
  disabled/selected/empty registries; radius0/mode1 rejection; budget exhaustion
  during second response query leaves every output byte unchanged. All7host
  sanitizer tests and OpenOrbis static build PASS.
- Extended check_scene_movement.py checks multi-scene sphere/point movement
  against single-scene response with duplicate geometry and disabled entries.
  Real3193DX files:1270sphere moves,1890queries,636contacts,635adjusted endpoints,
  1270world comparisons PASS. check_sight_scene.py regression:3810rays,
  3798two-scene comparisons,3810AI visibility results PASS. These are native
  integration checks, not end-to-end original actor or hardware proof.
- Next combine collision coordinate helpers with world_move and actual actor
  tick state. Need previous orientation snapshot timing, eligibility gates,
  gravity, association publication and special linked-object handling before
  claiming full original movement. Scene activation remains outstanding.

- Fixed a verified integration defect: root-motion suppression reads original
  actor+186 bit4000 (46d7xx), whereas core.header_flags is actor+180 from442a1c.
  WorldActor now owns separate runtime_flags186, zero in the allocation-stage
  snapshot, and passes it to root motion. Renamed helper argument/documentation
  to prevent conflation; arithmetic/API types unchanged. Regression: header180
  bit4000 does NOT suppress+5X; runtime186 bit4000 DOES suppress the same input.
  Earlier notes calling186 headerflags were misleading. Full startup runtime
  flag mutations remain unimplemented; do not copy header flags into186.
- messiah_world_actor_collide_sphere now joins coordinate prepare, world_move
  and coordinate finish, committing position[0], roundtripped position[2],
  core response flags and last movement snapshot atomically. Only ordinary
  positive-feet-radius branch462904..462acc, requires kind0/mode1/iterations5,
  searches all supplied scene registry entries. Caller explicitly provides real
  previous orientationa8 and runtime offset1ac plus requested_position/eligibility.
  No history, gravity, association-to-script publication, pose regeneration or
  special linked-object processing implied. Old pose matrices remain unchanged.
- Actor integration tests exercise actual pose-generated+5X target followed by
  empty-world collision commit: actualX1->6, oldposition stays1, collisionY12
  restores actorY2 after offset10. Invalid scene/config/nonfinite coordinate
  preserve entire actor and retained pose bytes. All7host sanitizer tests PASS.
  Root motion original oracle8192cases PASS, PS4static build PASS.
  City1Bob120pose regression retains hash63e0536750ded5b2. Worldprobe still
  does NOT call collision stage or activate scenes, so no gameplay claim.
- Traced history advancement to END of original actor update46209d..462182:
  reset velocity150/154/158, clear actor180 bit4, copy actor8 flags->0c,
  previous position30->3c, current18->30, orientation78->a8 (all12 floats).
  Must integrate after remaining response/publication services, not before pose.
  This stage is not implemented yet. No PS4 executable/PKG/hardware proof.

- Implemented explicit messiah_world_actor_finish_motion from46209d..462182:
  clears animation_velocity150/154/158, clears header180 bit4, stores core flags
  into new previous_core_flags(+0c), copies position[2]->[3] then[0]->[2], and
  all12orientation floats78->new previous_orientation(+a8). No counters, script
  calls, eligibility or automatic invocation. Call once at actual end of tick,
  after collision/publication, not before pose. Runtime186 remains untouched.
- collide_sphere now consumes stored previous_orientation instead of a separate
  parameter; caller still supplies runtime offset and eligibility. The history
  field starts zero in the allocation-stage snapshot, not an invented identity.
  A diagnostic resumed snapshot may explicitly set it; full constructor lifecycle
  still needs integrating before an initial game tick is claimed faithful.
- Extended actor integration test: pose+5X -> actualX6 after collision -> finish
  snapshots X6/oldX1 and clears velocity -> next pose/collision remainsX6 with
  zero queries. Checks all orientation components (including translation),
  header180 bit clearing, runtime186 preservation, flags snapshot, unchanged
  counters and collision snapshot, invalid handle rollback. All7host sanitizer
  tests and OpenOrbis static library build PASS.
- Located gravity reads for next investigation:448f9c uses actor148 gravity and
  actor140 vertical state;4491c9 adds gravity into140, within448a20 called after
  pose from461af5. Other path4c8436 also adds148 into140. Need trace gates and
  velocity/position semantics through full448a20, rather than assume generic
  Euler gravity. No new running viewer/game scheduler or PS4 package proof.

- Implemented messiah_actor_type20_motion: entire actor-local448a20 branch when
  type18d bit20 set. Clears core flags180000 first. Action byte3 bit20 then skips
  velocity/position changes. Otherwise gravity<0 updates vertical140 only when
  terminal14c>velocity; gravity>=0 updates only when terminal<velocity. Update
  is velocity - gravity * original float3.3333332538604736 (extended intermediate,
  float spill). Then adds all world velocity13c/140/144 components to18/1c/20.
  Original does not clamp to terminal, so overshoot is intentionally preserved.
  No ground query for this actor type. Native finite guards are atomic.
- WorldActor now owns physical_velocity(+13c), distinct from animation_velocity
  (+150). New apply_type20_motion stage uses current prepared action and core
  gravity/terminal values, updating requested target/physical velocity/coreflags
  together. Other actor types return-4, unprepared actor returns-1. Invoke after
  pose and before collision only when original update eligibility permits.
  finish_motion preserves physical_velocity. Global5b6848 clear/cache effects
  are not represented by the actor-local stage.
- check_actor_type20_motion.py executes FULL448a20 without hooks for8192cases:
  4152action skips,1762velocity changes PASS, compares entire original actor
  bytes after mapping native flags/velocity/position; random signs, equality and
  zero gravity, extra type bits. Native invalid-type/nonfinite rollback checks.
  Build shared oracle using native/src/*.c excluding probe/viewer, -shared -fPIC
  -O2 -ffp-contract=off -I native/include -lm. Local shared library:
  build/native-host/libworld-move-compare.so.
- Actor integration regression covers unsupported ground type rollback;
  gravity3 with velocity1 and terminal0 yields velocity-9 (overshoots), moves
  requestedY2->-7, actual stays2 until collision, then actual-7; finish retains
  velocity-9; next pose/physics requests-16. Actionbit20 skips motion but still
  clears core180000. Nonfinite rollback preserves all actor state.
  All7host sanitizer tests and OpenOrbis static build PASS.
- Next non-type20 branch448a71: X/Z velocity damping*float0.7, ground sweep,
  normal/material/association effects, vertical integration449199..4491dc and
  subsequent position/orientation correction. Existing ground_sweep/check may
  supply query inputs but cannot substitute for this full branch. No worldprobe
  scene activation or automatic scheduler integration yet. No PS4 PKG/gameplay.

- Added messiah_actor_ground_response for448c1e..448e36 plus449043..4492c5.
  Inputs: primary ground fraction/normalY/result position/query flags, already
  damped physical velocity/current requested position, gravity/terminal/radius/
  feet offset/actionflags. Optional actual fallback ray position AND flags.
  Missing required ray returns-4 with no output changes; no guessed ground.
- Grounded iff ((1-normalY)+1)*original double0.11 >=fraction and normalY>=
  original double0.7. Negative vertical velocity becomes0; fraction<=double0.11
  sets core80000. Ungrounded actionbit20 zeros vertical speed; otherwise adds
  gravity only when velocity>terminal (no clamp). Ground/primaryflags path
  distance176 uses original double-to-i32 masked-shift then signedlow16 of
  radius-feetoffset+20*fraction. Fallback path uses currentY-rayY and float
  spill(rayY+radius). Plane=(0,1,0,-(workingY-radius+2)) with original precision;
  world velocity adds to current position. Effective query flag4000000 sets
  actorstate188 bit20, including when supplied by fallback ray.
- This helper does NOT execute queries, clear initial core180000, damp X/Z,
  publish contact associations or transform actor with moving platforms. It
  supplies the verified static response stage for subsequent world integration.
- check_actor_ground_response.py executes original448bed..448e36 including all
  relevant449xxx branches; only42b0d0 fallback query is stubbed with explicit
  position/flag outputs.8192cases PASS,2402fallbacks,499new grounded flags.
  Compares velocity/position/model plane bytes, flags/state/distance; random
  thresholds includingfloat0.7 vsdouble0.7, action suppression, gravity signs,
  signed16 distance wrap. Missing required ray tested atomically against actual
  original call occurrence. Association-copy side effects are outside helper.
- Native tests cover grounded stop, unsupported missing-ray rollback, falling
  gravity, ray plane/distance, special query flags and nonfinite rollback.
  All7host sanitizer tests and OpenOrbis static build PASS. Next wire real
  sphere ground query and fallback ray through scene/world services, preserving
  initial X/Z damping and global/association snapshots. Dynamic platform path
 448e36..448f90 still pending. No PS4 executable/PKG or gameplay proof.

- Added messiah_world_actor_apply_ground_motion: non-type20 physical stage now
  calls real world_move for the ground sphere and, only when response needs it,
  a point ray from identical start to startY-1000. Uses explicit runtime offset,
  previousposition[2], positive feet radius, selected scene index orSIZE_MAX.
  kind0/mode1/iterations1 required; ray uses mode0. scene_budget is per query.
  X/Z physical velocity damped with original float0.7; initial core180000 cleared.
  Atomically commits requested_position, physical_velocity, flags/state,
  ground_distance176, ground_plane and primary/fallback query snapshots.
  Actual position/poses stay unchanged until subsequent collision/update stages.
  Primary material/association snapshot retained separately from fallback ray.
- Type20 and actionbyte3 bit10 return-4; bit10 needs original shared collision
  globals (normal/material/association can be retained from prior query), so do
  not invent an actor-local replacement. Dynamic-platform correction and script
  association publication are not performed. This remains serialized geometry.
- Traced42b0d0 fully: wrapper clears global5b6834, calls42a270 radius0/mode0 with
  forwarded arguments and returns position. Existing point loop is suitable for
  static fallback. check_collision_move.py --ray-wrapper now executes full
  original wrapper + loop, stubbing scene contact queries identically as before:
  1000cases/1950queries/50zero-motion PASS. No full original scene traversal claim.
- Native integration regression covers empty-world sphere+fallback, X/Z damping,
  Ygravity, distance/plane, actual-position and pose preservation, invalid scene
  rollback and actionbit10 missing-service rollback. All7host sanitizer tests
  PASS; OpenOrbis static library build PASS.
- world_probe accepts optional --ground-probe AFTER the three animation seeds.
  Builds separate diagnostic registry with selected spawn scene enabled/loaded;
  does NOT mutate SCN/game activation. Current120pose check remains unchanged.
  City1Bob1439 action534: type8/actionflags66, ground sphere misses, fallback
  ray hits, distance224, velocityY-2, targetY225.08728->223.08728. Real assets,
  one native ground stage only, no movement commit/scheduler or visible gameplay.
  Next dynamic-platform response, association publication, shared-global bit10
  semantics and full actor tick ordering. No PS4 executable/PKG/hardware proof.

- Added --motion-probe to world_probe after the animation RNG seeds. Runs120
  explicit update_pose -> apply_ground_motion -> collide_sphere -> finish_motion
  stages using a single selected scene diagnostic registry. Seeds previous
  orientation from current as an explicit resumed snapshot; not constructor or
  eligibility proof. Uses existing pose snapshot before movement; owned assets
  remain alive, scratch freed on errors, no SCN activation mutation.
- City1Bob1439/action534 now demonstrably falls in native static-world stages:
  Y225.08728 ->32.0098648,15height changes,1movement contact; velocity reaches-20
  then becomes0 onstep16. Height/grounded/zerovertical velocity retain105final
  steps. Horizontal animation root motion continues; physical X/Z velocity0.
- tools/check_world_motion.py tests all8SCNs with local legitimate assets,
  120steps each. Requires a lower final height, actual changed height, grounded
  flag and zero vertical velocity plus at least60consecutive settled steps.
  Reports all-axis stationary_tail separately: all0 because animation root
  motion continues, not physics-induced drift. The initial all-axis-still
  assumption was disproved by trace: e.g.C3_Mz tick120 rootDZ=-0.131641895 with
  physicalVX/VZ0, correctly changing Z while grounded. Do not freeze that motion
  to make a landing test pass. Final settled tails: C3_Mz104,City2107,city1105,
  city3106,cryo104,priest93,redlite103,satan91.960steps PASS.
- This turn changes host diagnostics/tests only, not PS4 runtime. Host diagnostic
  build and actual-asset landing regression pass. No new executable/PKG or
  physicalPS4 evidence. Original scripts, scheduler, dynamic platforms remain.
- Further publication investigation:461e5c stores cache pointer; core04000000
  ORs state188 bit20;461e81 stores coreflags1c8,fraction1c4,contactcount bytes
  1be/1bf. When core180000 set,461ee0 savesnormal1f4..1fc and derives face/angle
  using420090/44df80;462074 snapshots collision start1e8..1f0 then4cd1e0.
  Existing messiah_collision_angles may supply arithmetic but shared original
  collision globals must be modeled first: zero-length movement retains prior
  normal/fraction, while actor collide currently starts a fresh snapshot. Do not
  publish zero-initialized movement normal as if it were original ground normal.

- World actor registry now owns MessiahWorldCollisionCarry: represented shared
  fraction(global5b1934), normal(5b1994..9c), response_marker(5b193c). Read-only
  accessor messiah_world_collision_carry returns current context orNULL. These
  fields belong to the world query stream, not an actor's history. Starts zero
  in explicit startup snapshot; no cache/full collision-global claim.
- Ground stage seeds its sphere with prior world carry; optional fallback ray
  seeds from the completed primary query. Sphere actor movement likewise seeds
  from last successful world query. Last query capture commits with actor only
  after complete stage success, so late physics/coordinate failure rolls back
  shared state too. External direct scene queries currently do not update this
  registry; scheduler/script services must eventually use the same context.
- Expanded original check_collision_move.py to randomize incoming fraction,
  normal and response marker, then compare these fields after every query loop,
  including zero-length and misses.1000sphere +1000ray-wrapper cases PASS,
  each1950queries/50zero-motion. Original scene queries still scripted; numeric
  carry behavior is verified against original42a270 (+42b0d0 forray).
- Native regression: primary empty-world ground query producesfraction1 but
  subsequent NaN gravity fails; world retains initialfraction0 and actor bytes.
  Successful ground stage then second actor zero-length sphere movement retains
  sharedfraction1. Invalid follow-on input preserves both actor and shared data.
  All7host sanitizer tests and PS4static build PASS.
- Actual eight-level landing regression rerun PASS960steps with same settled
  tails104,107,105,106,104,93,103,91; report artifacts/world-motion-carry.json.
  Next collision angle/contact publication from461e5c..462095, plus global
  association/cache fields for actionbit10. Those remain unimplemented; do not
  present this three-field carry as complete collision globals. No PS4 gameplay.

- Added messiah_collision_publish_actor, original461ed2..462095: core180000
  gates normal1f4..1fc and angle updates. Facing=(orientation[2],-orientation[8]);
  displacement=(priorcollisionstartX-actor30X, priorcollisionstartZ-actor30Z)
  with float spills before original normalize/angle math. Always snapshots new
  collision start into1e8..1f0 afterward; old normal/angles retained when gate
  absent. Material/other queryvalid bits preserved. Native finite/overflow guards
  leave all outputs unchanged; skip gate permits absent unused vectors.
- check_actor_contact_publish.py runs complete461ed2..462095 including real
  420090 and44df80 without hooks:8192cases/6142angle updates PASS byte-exact
  angle words, retained normal and previous start. Covers zero normals/facing/
  displacement and skip gates; material preservation and nonfinite rollback.
  Standalone oracle build: cc -shared -fPIC -O2 -ffp-contract=off -I native/include
  native/src/collision_math.c -lm -o build/native-host/libcontact-publish-compare.so.
- World carry now also captures last query start/contact count. New explicit
  world_actor_publish_contact runs after sphere response, before finish_motion:
  updates actor contact state, coreflag snapshot/fraction/contactcount(low8),
  state188 bit20 for core04000000. Ground stage publishes primary material into
  contact.queries with material-valid flag (fallback ray does not replace it).
  world_actor_collision_query exposes18/44/26 via existing checked query helper.
  No cache association, second/dynamic contact counter, type20 object mutation,
  or4cd1e0 callback implied by actor-local publication.
- Native tests cover unavailable angles before publication, material query,
  angle/face queries, state flag, invalid-input atomic rollback, retained values
  when gate clears and unknown query output preservation. All7host sanitizer
  tests and OpenOrbis static library build PASS.
- --motion-probe now publishes contact before history, then requires query18,
  44 and26 to succeed at the end and prints values/normal. All8levels/960steps
  landing regression PASS with minimum91settled finalsteps; local report
  artifacts/world-motion-contact.json. This uses real native contact data,
  but actor scripts still aren't run by the motion probe.
- Next script/world service integration and remaining contact callbacks/cache/
  dynamic-platform semantics. Fullactor eligibility, startup state and scene
  activation remain pending. No PS4 executable, PKG or hardware gameplay proof.

- Added world_actor_run_script in native/src/world_script.c: actual owned actor
  variables/model, caller globals, live contact queries18/44/26 with no external
  fallback. Other queries prefer actor core then explicit external service.
  ActorFlag and ordinary Direction/State mutate actual actor; linked modes
  delegate. External lookup/fault/print/camera/action/vector/AI/light/init
  callbacks preserve original external.context and are installed only if present.
  Callback must not remove current actor or replace its variable storage. Script
  execution is deliberately nontransactional, matching existing VM writes.
- Native tests cover query assignment, missing-contact failure without fallback,
  external query and camera context, missing camera service, actor flag mutation
  and nested CallSub lookup/flag mutation (two completed operations). All7host
  sanitizer tests and OpenOrbis static library build PASS.
- Motion probe runs three synthetic contact query assignments through this binding
  after each level diagnostic. check_world_motion.py requires exactly one script
  report with3operations per level. All8levels/960steps/24script operations PASS;
  artifacts/world-motion-script-bindings.json. Original Bob scripts are NOT
  executed by this diagnostic. Next integrate original actor programs and their
  explicit AI/action/world services; no original scheduler or PS4 executable yet.

- Added world_probe --script-probe (same arguments as --motion-probe) to execute
  the original actor CMP program after diagnostic120motion steps using live world
  binding. Constructor global variables and cached owned subroutines live until
  invocation finishes; nested faults are reported and all buffers released.
  Existing vector operations use actual actor variables/position and active call
  parameters. Camera controls explicit1,0,0; properties/print/action query59 are
  real existing services. Missing services remain errors, not successful skips.
- Actual city1 Bob1439 program83 completes19operations/24conditions, sets camera
  valid11, stops query28 mask2 at command30 (condition failure). Exit1 is expected
  missing shared game clock, NOT passing fullscript. No clock value invented.
  Report artifacts/world-original-script.log. This differs from isolated
  script_probe's24ops/201 because that probe supplies additional services/state.
- Host build and7sanitizer tests PASS;8level960step/24synthetic-query regression
  PASS before final subroutine/vector adapters (adapters are script-probe-only).
  Next provide explicit shared world game state/counter and then AI/action
  lifecycle services for this original-script path. No scheduler/PS4gameplay proof.

- World actor registry now owns shared MessiahGameState. Starts unknown; explicit
  world_counter_set initializes/restores and world_counter_advance performs the
  already verified original counter stage once, modulo32. Read-only world_game
  accessor. Query28 in world script binding uses this state exclusively, with
  no external fallback. Actor invocation never advances the shared counter.
- Tests: unknown counter fails despite external query service; advance unknown
  fails; UINT32_MAX yields signed-1 through VM for two different actors; neither
  invocation advances it. Explicit advance wraps to0; unavailable contact and
  other external-query behavior preserved. All7sanitizer tests PASS; OpenOrbis
  static library rebuild PASS (not executable/hardware proof).
- world_probe --script-probe [counter] accepts optional decimal uint32 snapshot,
  initializes it ONCE after world creation. Omission preserves unknown semantics.
  Negative/overflow/junk inputs exit2 before asset reads. Counter0 and1 both reach
  command30 operation35, type7 SpawnAction586, after19ops/25conditions; exit1
  remains missing action service. Counter0 log includes decoded request586.
  Reports artifacts/world-original-script-clock-{0,1}.log. No invented scheduler
  cadence or auto counter advance. Next implement world-owned action transition
  resources/playback/history/rotation so script SpawnAction can actually run;
  current prepare_animation is one-shot, cannot be used to fake a transition.

- Added world_actor_spawn_action: prepared positive-action transition through
  existing verified actor_spawn_action helper. Actor owns linked action-resource
  cache (initial resource included), retained until removal for all current/old
  blend and pose_binding references. Repeated record reuses arrays; new entry
  allocation bounded by aggregate cache bytes. Immutable same CMP/archive contract.
  Empty/same/state/class no-op gates preserve original behavior; failed resource
  prep/selection/skeleton scale validation preserves actor/RNG. Header radius32
  and signed offset34 retained at spawn. Current action52B still owned inline.
- Commits previous_action, selectedgroup, resources, body fields, rotation and
  model/poseflags together. Synchronizes playback.rotation with action_rotation
  before transition and back afterward; playback.model_flags with pose.flags,
  including first-delta suppression bit1 and clearing on pose evaluation.
  world query61 reads owned unsigned previous_action (requires animation_ready).
- Tests budget rollback including actor/RNG, transition0->1->2->1 during blend,
  original previousgroup survival, cache reuse without growing, pointer repair,
  three subsequent poses completingblend, zero first rootdelta, same-action no-op
  retaining RNG. All7host sanitizer tests and PS4static library build PASS.
- world_probe script SpawnAction adapter now uses actual world resources and
  shared animation RNG. city1 Bob534->586 succeeds, previous534/blend3; original
  program83 completes23ops/30conditions then fails command45/op58 type4 call208
  AIupdateAIvars. Explicit post-stop diagnostic pose succeeds25nodes/blend2.
  artifacts/world-original-script-action.log; exit1 remains expected unresolved
  service, not fullscript pass. Negative action/constraint/sound dispatch missing.
  Next AIupdateAIvars adapter against actual world snapshot/links, then201 search
  scheduling. Still no full scheduler, PS4executable/PKG/hardwaregameplay proof.
- Eight-level motion regression also PASS960steps/24synthetic query operations;
  artifacts/world-motion-action-cache.json. Original script result remains separate.

- Added world_actor_update_ai(world,handle,links,count,target,group_target,budget,
  memory_limit). Caller gives ordered MessiahWorldAILink entries with live handles
  and attachment/group indices(SIZE_MAX absent). All entries must have initialized
  AI; duplicates/stale handles/out-of-range links rejected. Explicit list membership
  and order remain host responsibility, no inferred original registration order.
  Scratch views use actual owned AI/core flags/type/health/position and retained
  original signed header health28. Calls verified messiah_ai_update; commits actor
  AI plus target+14 reset atomically; self-reset already included beforeincrement.
  No acquisition/queue/scheduler implied. Bounded allocation and validation visits.
- Tests two actors: health75/100, target reset99->0, actualdistance3, self-target
  reset then increment1. Missing budget, stale/duplicate/out-of-range links, cyclic
  group chain, NaN target position after staged target reset and zero header health
  all fail without AI mutation. All7host sanitizer tests and PS4static build PASS.
- Original world script probe supplies single actual prepared actor with explicit
  absent links/targets; refuses that diagnostic assumption if registrycount!=1.
  Bob534->586 action, AIupdateAIvars208 now succeed;24ops/30conditions then call201
  at command45/op59 offset4853603. Exit1 denotes missing target search service.
  Extra post-stop pose still succeeds25nodes/blend2. Local log
  artifacts/world-original-script-ai.log. Next201 decode/dispatch and world target
  scheduling/search integration using existing timers/queue/perception helpers.
  No PS4executable/PKG/hardwaregameplay proof or complete scene population yet.

- Call201 decoder/VM dispatch added: MessiahScriptTargetCheck{key,uint32;
  interval,int32;force,uint8}. Original4575e0..457691 resolves signedword+8
  through scalar selector1, spillsdouble and custommaskedshift conversion;
  force is raw word+10!=0, not scalar resolved; key preserves all32bits at+24.
  Callback ai_target_check required, forwarded through world binding with its
  original external context. Missing/failed service remains VM operation failure.
- check_target_check_decode.py runs full original operandblock including actual
  44d990, nohooks, stops before4b79b0.8192immediate/local/global cases PASS,
  including nonfinite floats/highbit integers, signedshort intervals, forcewords.
  artifacts/target-check-decode-oracle.json. Existing CallSub ctypes service table
  updated to complete current callback layout (including light/init slots).
- Native tests verify key0x800000ff, interval-2, force0x8000 normalized1, VM
  callback execution without model, missing service failure and malformed/input
  failure preserving decoded output. All7sanitizer tests/PS4static build PASS.
- Actual Bob call reaches forwarded service: key5450 interval10 force0.
  Probe explicitly logs unavailable scheduler/search and returnsfailure; still
 24ops/30conditions command45/op59, not an implemented search. Local log
  artifacts/world-original-target-check.log. Next wire timer/RNG/queue commit
  and eventual search against explicit world snapshots; never treat accepting
  an unprocessed queued job as completed search or gameplay.

- Added messiah_ai_target_schedule_dispatch combining existing original timer
  gate/jitter/deadline with queue insertion or immediate search service. Caller
  owns timers,queue,RNG,actor token/work kind. Skipped check consumes no randomness
  and permits absent queue/service. Due unforced enqueues (or preserves existing
  actor job regardless kind); forced invokes actual required callback. Capacity
  preflight prevents partial timer/RNG/queue changes. Callback must neither read
  nor mutate scheduler inputs and must leave its own state intact on failure;
  commit after callback intentionally supports native failure rollback.
- Unit coverage initial queue, fullqueue rollback, duplicate actor at capacity
  preserving old argument/kind, failed immediate search rollback, fulltimer
  rejection before callback, forced success retaining preexisting queued job,
  equal-deadline skip. All7host sanitizer tests and PS4static library build PASS.
- tools/check_ai_dispatch.py executes full original4b79b0 through timer writes,
  actual RNG and actual4b7870 queue. Only allocation and immediate4b7ab0 search
  callback replaced.4096cases PASS:2036immediate/804queued/1256skipped. Compares
  callback actor/interval, complete timer/queue lists and final RNG, including
  existing same/other actor queue entries. artifacts/ai-dispatch-oracle.json.
  Shared oracle: cc -shared -fPIC -O2 -ffp-contract=off -I native/include
  native/src/ai.c native/src/collision_math.c -lm -o build/native-host/libai-dispatch-compare.so.
- This does not itself implement perception or make the world script succeed:
  world_probe still reports missing201 service. Next give world actors persistent
  timers and world shared CRT seed/queue, then real search execution using live
  scene/actor snapshots; pending work must not be represented as a completed search.

- World now owns MessiahWorldAI{queue,random_state,ready}; explicit one-time
  world_ai_prepare(capacity,seed,limit), unknown until prepared. CRT RNG separate
  from animation RNG and game counter. Read-only world_ai accessor. Actor owns
  ai_timers; reserve_ai_timers grows with preserved deadlines, no shrink/reset.
  Owned queue/timer storage freed on world/actor destruction. Allocation bounded.
- world_actor_check_target uses actual actor.active_time (original190), stable
  nonzero handle as queued token and kind201, plus verified schedule_dispatch.
  Must have actual AI and explicitly initialized scheduler. Missing immediate
  search fails; deferred acceptance is not execution. Callback contract forbids
  scheduler/timer access, recursive scheduling/removal; actual AI results allowed.
- world_ai_work_step processes oldest work. Requires explicit live AI-list handles
  to establish eligibility; drops removed/no-AI or absent-from-list actors without
  running. Budget/callback failure preserves queue. Monotonic actor handles prevent
  a later actor reusing a stale job. No implicit ordering/cadence/counter advance.
- Tests one-time seed init, allocation budget, timer growth preservingdeadline,
  fullqueue rollback with unchanged RNG/other actor timers, budget failure, callback
  failure and retry, correct actor/interval delivery, immediate failure/success,
  drop absentfromAIlist, and drop removedactor. All7host sanitizer tests and
  PS4static build PASS. World probe intentionally still reports unavailable201:
  next implement actual world perception snapshot/services and result publication,
  then bind/drain queue; do not turn a job acceptance into a successful search.

- Added world_actor_search with explicit live handle array plus AI/object traversal
  indices, parent/target indices and bounded MessiahWorldAISight context. Snapshots
  actual AI/core/state/position/body radius, constructor header category13/range100/
  sightbone118, prepared action byte5 noise, and selected pose bone translation.
  AI sight angle uses actual orientation; visibility follows existing both-pose
  rule. Ray scene token resolves to registry index, kind from perception, mode0/
  iterations1 through actual world_move with staged shared carry. No dynamic cache.
- Success publishes up to20owned {handle,kind} contacts, AI countb8/flagsb2,b3/
  elapsed18 and all seen18f bytes together with collision carry. Original pointer
  slots remainzero; native references never enter record pointer slots. No current
  target assignment. Errors preserve all actor/carry state (scratch expendable).
- Twoactor test verifies visible enemy contact/seenflag/elapsed reset with real
  angle+empty-world ray, ownedhandle and zero originalpointer; invalid scene ray,
  duplicatehandle and allocationlimit fail atomically. Moved AI fixture block
  after independent movement tests so search's shared carry cannot erase their
  initialfraction0 rollback coverage. All7host sanitizer tests and PS4static PASS.
- world_probe --script-probe [counter [ai-seed]] optionally prepares explicit
  world CRT seed, peractor32timer reserve, real selected-scene ray workspaces.
  Its single-actor callback invokes world_actor_search, refusing registrycount!=1.
  After VM run, explicitly dispatches queued work and requires successful search;
  scriptstatus and queuestatus logged separately. This is diagnostic order only.
- City1 Bob with counter0/CRTseed1: SpawnAction586 and AI208 succeed;201 request
  key5450/interval10 schedules one job; actual search succeeds0contacts and queue
  becomesempty. Originalscript completes28ops/33conditions, stops command54/op64
  type4 call83 offset4854063. Post-stop actionpose25nodes/blend2 succeeds.
  artifacts/world-original-script-search.log; exit1 still unresolved service,
  not gameplay. Next decode/integrate83 and expand actual scene population;
  separate geometry occlusion integration test remains desirable.
- Unchanged eight-level motion sequence rerun PASS960steps/24syntheticqueries;
  artifacts/world-motion-search-regression.json. No nativePS4executable/PKG/hardwareproof.

- Identified Call83 table80aae0+83*4 ->454220: args raw signedword+8
  enabled, raw signedword+10 convertedfloat radius, raw word+2!=0 set_target;
  opflags ignored (no scalar resolution). Calls44c4b0. Bob operation4854063
  requests enabled1/radius100/set_target0. Script/world dispatch still missing.
- Implemented messiah_actor_nearby for complete44c4b0 semantics: ordered FIRST
  qualifying AI-list actor, actor_flags194 bit100, strict squaredradius compare
  against candidate.pos18-observer.pos18+candidate.offset54. Includes observer
  itself; not nearest. x87 ordering (dy²+dz²)+dx², radius² roundeddouble.
  Hit updates shared headerclass5d257c/type5d2580/rank5d2584. enabled0 clears
  sharedfields; enabled miss leaves previousglobals intact. set_target clears
  observer23c first, stores hit only when nonzero; represented as native index
  with SIZE_MAX absence. Used nonfinite inputs fail atomically, bounded traversal.
- tools/check_nearby_actor.py executes full44c4b0 without hooks:8192cases PASS,
  1444hits, compares all shared fields and retained/cleared/selected pointer
  mapped to native index. Covers negative radii, exact boundaries, offsets,
  disabled and misses. artifacts/nearby-actor-oracle.json. Shared oracle build
  uses ai.c+collision_math.c -shared -fPIC -O2 -ffp-contract=off -lm.
- Native tests first-vs-nearest, self-position, strict boundary, offset, retained
  globals on miss, reset, traversal/nonfinite rollback. All7host sanitizer tests
  and PS4static build PASS. Need world-owned shared proximity result/selected
  handle and correct actor+54 offset lifecycle before connecting83; do not silently
  substitute zero offset or reuse previous collision position. NativeWorldActor
  does not currently represent that vector. Original script still stops83.

- Investigated actor54 lifecycle: existing original4455db..44564f position oracle
  explicitly verifies54..63 remains sentinel. Scanned direct writes/LEAs and
  modelinstance442510; no full actor54 writer lifecycle established. Do not infer
  it from unrelated structs'54 fields or substitute collision position.
- Added explicit finite world_actor_set_nearby_offset, initiallyunknown; world
  nearby service rejects eligible(actor_flags100) candidates without it. Disabled
  or ineligible paths do not need it. Caller supplies actual orderedAIhandles;
  shared class/type/rank zero startup snapshot and observer23c selectedhandle owned.
  Miss retains globals, set_target controls selectedhandle clear/update; distinct
  from AI target1c. All errors preserve state; table allocation/traversal bounded.
- Call83 rawoperand decoder, VM callback and world context forwarding added.
  check_nearby_decode.py compares full454220..45425a nohooks4096cases PASS, flags
  ignored, signedshort enable/radius and boolsettarget. Native tests callback
  missing/error handling, invalidsize and no scalar lookup; world tests reject
  unknownoffset then select firsthandle with explicit offsets, retain/clear onmiss
  and finite setter rollback. All7host sanitizer tests, PS4static and31CallSub
  oracle regression PASS. ctypes service table updated for nearby callback slot.
- Real city1 Bob --script-probe0 1: nearby flags02010000 exclude him (no100),
  offset_known0, service succeeds retainingzero globals WITHOUT reading offset.
  Originalscript32ops/34conditions stops rootcommand55/op65 CallSub2134; nested
  command4/op3 is type4 call157 atCMP6452082. QueuedAIsearch still executes and
  drains; pose remains valid. artifacts/world-original-nearby.log. Next157 and
  shared query exposure; unknown54 lifecycle remains required for eligible actors.
  Not complete game population/scheduler or nativePS4executable/hardware proof.

### Call157 and actor field separation

Call157 (`AIVision`) at original457370 resolves signedword+8 through44d990
selector1, applies the original integer conversion, and writes boolean4f710c.
The native decoder and world-owned game snapshot now implement this operation.
Only its debug-label consumer47b44e has been identified; this flag does not
claim to enable native perception or render an overlay. Unknown state remains
explicit through MESSIAH_GAME_AI_VISION validity. The complete original handler,
including the actual scalar resolver and no hooks, matches8,192 immediate/local/
global cases, including nonfinite operands (artifacts/ai-vision-oracle.json).

Corrected world adapters that conflated three original actor fields:
- +8 is core.flags, still used by AIUpdate.
- +188 is actor_flags, used by animation clock, ground response, contact bit20,
  and AI-search flags.
- +194 is script state, used by nearby bit100 eligibility and AI-search state.

Standalone comparison helpers already used the correct offsets; the error was
in the world snapshots/commits. Regression tests distinguish188 from194 for
animation, contact publication and nearby eligibility, and distinguish188 from8
using AI-search range expansion. Seven host sanitizer tests, PS4 static archive,
and eight-scene/960-step motion regression pass. The CallSub ABI regression
passes31 cases with the new callback slot.

The real city1 Bob probe now executes33 operations/35 conditions, then stops on
query5 mask1 inside subroutine2134 (stage1 command7). Nearby reads actual194 state
00000051, so Bob is ineligible without needing an invented+54 offset. The AI queue
drains and the post-script action586 pose remains valid. Local evidence:
artifacts/world-original-ai-vision.log and world-motion-flag-mapping.json.
This supersedes the earlier nearby diagnostic that printed188 flags02010000.
Next: resolve query5 from original code; establish actor+54 lifecycle for eligible
nearby candidates, complete scene population and scheduling. No PS4 executable,
package or physical-console gameplay has been established.

### Shared consuming cheat-code queries

Queries5/10/11 are VCheatCode/2/3 in the supplied Defines.h. Original44e26d,
44e32d and44e346 return global5d44cc/c8/c4 AND mask, then clear precisely those
masked bits. Added a separate mutable game query, world-owned three-word snapshot,
and explicit validity. Unknown state fails without external fallback or mutation.
The ordinary counter query remains read-only. Tests run the same VM query through
two actors, proving shared consumption and preservation of the other two words.
The diagnostic world probe explicitly supplies an empty cheat snapshot alongside
its existing explicit counter snapshot; no keyboard-sequence processing is claimed.

The producer4799b0 ORs recognized sequence values at479a53/479a67/479a77;
timeout path479cc8 clears all three words. These producer/timing paths remain
unimplemented. Query77 is VCheatKeys, original44ee67 reads global4fdb50 unmasked;
its writer/lifecycle is the next investigation, not an assumed zero value.

check_cheat_queries.py passes24,576 comparisons through full original44e1f0,
checking return values, all three globals, repeated consumption, signed masks,
and independent counter/AIVision fields. Game-counter regression passes4,096
reads and4,096 increments plus reset blocks. Seven sanitizer tests and PS4 static
archive build pass. Reports: artifacts/cheat-queries-oracle.json and
artifacts/game-counter-cheat-regression.json.

Real city1 Bob probe now reaches33 operations/105 conditions, stopping query77
mask1 in subroutine2134 stage1 command80. Root CallSub is command55/op65;
AI queue still drains and post-script pose is valid. Evidence:
artifacts/world-original-cheats.log (expected exit1). This advances70 conditions,
not extra operations, and remains a diagnostic single actor, not a full game
scheduler, PS4 executable, package or physical-console test.

### VCheatKeys mode snapshot

Query77 at44ee67 returns full global4fdb50, ignoring the mask and leaving state
unchanged. Implemented as a separately valid world-owned game field and explicit
setter; unknown state fails without external fallback. Values are not boolean
normalized. Two-actor VM regression verifies full signed value and repeated reads.
The debug-key mode is distinct from consumed VCheatCode bits and physical keys.

Original writers:488e47 saves the mode to5d3d90 and clears4fdb50 at488e4c;
48918b restores it at489198. Keyboard-controlled paths clear at48937b and set1
at4893dd. Full key combinations/input scheduling remain unimplemented. The word
lies in the zero-filled tail of .data (RVA sectionea000, rawsize13000, offset13b50).
The diagnostic supplies explicit mode0; it does not claim those writer paths ran.

Extended check_cheat_queries.py passes8,192 full original query77 comparisons
with zero/random masks, signed boundaries, repeated reads and unchanged game
fields, alongside24,576 consuming query regressions. Counter reads/increments
remain4,096 each with three reset blocks. Seven sanitizer tests and PS4 static
archive pass. Local reports: artifacts/cheat-keys-oracle.json and
artifacts/game-counter-cheat-keys-regression.json.

Real Bob probe now reaches33 operations/106 conditions; next missing query21
mask54 (VKey), subroutine2134 stage1 command102. Original44e47a indexes byte table
4fe1a4 by the query mask and returns that index when the byte is nonzero, otherwise0.
Next establish input-table extent/lifecycle and native ownership/input bindings;
do not replace the query with unconditional0. AI queue drains and action586
post-script pose remains valid. Evidence: artifacts/world-original-cheat-keys.log
(expected exit1). Still no full scene scheduler, PS4 executable or hardware test.

### Native keyboard stage and VKey

Established256-byte arrays: mode4fdfa4, held4fe0a4, active4fe1a4. Original41126d
clears64 dwords per array, and successful device loop4119af..411a42 iterates256
entries. The raw device high bit means down; low bits are ignored. Nonzero mode
emits only the first pressed update using held as a latch; zero mode stays active
while down. Suppressed key4eab50 emits nothing until release clears suppression
to-1. Release clears held and active; held is otherwise unchanged for level mode
or a suppressed press. Added native MessiahKeyboard with prepare, step and query,
owned by the world and unknown until explicit preparation. Preparation accepts
explicit mode configuration and suppression, not an assumed game key binding.

VKey21 at44e47a returns its index when active, otherwise0, without consuming.
Native rejects indices outside0..255; original has an unchecked memory read.
VM assignment syntax supplies mask-1, so using VKey as an assignment deliberately
fails; conditional syntax supplies the actual key index. Tests check unknown and
invalid-index failures without external fallback, repeated reads, edge/hold/release/
repress behavior. The real Bob conditional is exercised by the world probe.

check_keyboard.py compares the full original successful input loop (no hooks)
over3 consecutive frames in1,024 randomized scenarios, including arbitrary
mode/held bytes and suppression. All3,072 updates match all arrays and suppression;
786,432 full dispatcher query21 reads match. Local artifacts/keyboard-oracle.json.
Seven sanitizer tests and PS4 static archive build pass. Device polling/reacquire,
mode changes by scripts, OS/controller mapping and game input scheduling remain
unimplemented; callers must not run the successful stage after a polling failure.

Diagnostic world probe explicitly prepares zero modes/no suppressed key and one
all-released input snapshot. Real Bob now reaches34 operations/107 conditions,
stopping nested2134 stage2 command108/op177, type4 call35 CheckTriggers atCMP6460978.
Root remains CallSub command55/op65. QueuedAI work drains and post-script action586
pose remains valid. artifacts/world-original-keyboard.log (expected exit1).
Next implement actual trigger checking from original code and scene ownership;
no full gameplay, native PS4 executable/package or physical-controller proof yet.

### CheckTriggers investigation and spherical gate

Call35 handler453010 passes actor and actor234->1c to4400b0; ignores operands.
4400b0 returns immediately for zero word scene14 (without clearing actor flags).
Otherwise actor188 is AND ffffdff9, clearing2/4/2000. It walks scene58 via
trigger40, clears trigger28 bit8000, invokes43f720(trigger,actor,1), and remembers
any nonzero result with trigger2a bit40. Subtlety: the head is processed directly;
subsequent links with flag2 are skipped. Preserve this rather than treating all
nodes uniformly. When shared5d2574 is nonnull, actor180 lacks bit2 and no qualifying
bit40 trigger hit, it restores camera5ce300 floats1b0/1a8 from nonzero signedword30/
unsignedword32 of that shared trigger, then clears5d2574. Camera effects remain
unimplemented, as do trigger activation, animation, scene changes and recursion.

43f720 selects plane-crossing geometry for flags2a bit20. Other triggers use
43f956..43f9c4 spherical gate: actor position18 minus trigger0c plus actor offset1a0;
combined radius is unsigned actor19c plus float trigger24. Squares use extended
precision, with squared radius and final squared distance spilled to double;
distance order is (dy*dy+dz*dz)+dx*dx. The comparison is strict (<), and false
check_distance bypasses it. Negative trigger radius is not clamped.

Implemented messiah_trigger_sphere_test in native trigger.c/header. Finite inputs
required; errors preserve output. This is a geometry stage, not a successful
CheckTriggers callback. The original script continues to stop at call35 until
real scene traversal and effects are connected. Full43f720 includes more than
this geometry gate and must not be replaced with a distance-only success result.

check_trigger_sphere.py compares8,192 original branch decisions (6,098 hits),
including exact radius boundaries and adjacent float32 values, random finite
positions/offsets/radii, negative radius and bypass. Only stop hooks at the two
branch destinations; no original arithmetic is replaced. Local evidence:
artifacts/trigger-sphere-oracle.json. Seven host sanitizer tests and PS4 static
archive build pass. No PS4 executable, package or hardware proof added.

### Plane trigger geometry

Added messiah_trigger_plane_test for original43f74c..43f891 (trigger2a bit20,
non-null trigger24 geometry). Reads current actor18 and previous actor3c against
five float4 plane equations at geometry3c..88. The first equation accepts current
signed distance<=0 and requires previous distance>0; all four side equations
require current distance<0. All six comparison constants809c58..809c6c are0.
Dot-product order is (z*c+y*b)+x*a+d in extended precision. Previous-plane
coefficients are spilled to doubles by the original but are exact float values,
so conversion introduces no rounding difference. Native finite-input guard
preserves output on errors. No radius expansion or normalization is performed.

check_trigger_plane.py executes original geometry instructions with only stop
hooks at hit43f891 and miss43f8d0.8,192 comparisons pass (473hits), covering random
planes/positions, current/previous/side exact boundaries and near-zero side
constants. Spherical8,192-case regression still passes. Seven sanitizer tests and
PS4 static archive build pass. Local reports: artifacts/trigger-plane-oracle.json
and artifacts/trigger-sphere-plane-regression.json.

This completes both geometry predicates investigated inside43f720, not the
CheckTriggers operation. Original hit path still needs actor core8 bit2000000,
trigger28 bit8000 and actor6c plane-normal publication, plus message/camera and
other flag-dependent effects. Geometry plane construction/ownership and real
scene trigger traversal remain to connect. Bob still stops CheckTriggers; no
claim of new script progress, PS4 executable or physical-console validation.

### Original asset trigger geometry binding

Added messiah_3dx_trigger_geometry using existing bounded41d1e0 trigger/link/span
resolution. Sphere data is record0c position and24 radius; plane data is five
float4 equations at auxiliary3c..88. Kind0 means a plane with absent geometry,
kind1 sphere, kind2 planes. Nonzero unresolved resources fail rather than being
silently treated as absent. Coordinates/planes require finite values. Geometry
is an immutable initial snapshot, not runtime trigger state or activation.

Real corpus discovery: S1r6.3dx trigger7, flags8, has radius NaN. The earlier
finite-radius rejection was incompatible with actual assets. Sphere geometry
now preserves that value, and messiah_trigger_sphere_test follows original
unordered-comparison behavior: NaN radius misses when distance is checked;
explicit bypass still succeeds. Infinity is likewise handled by the original
squared comparison. Coordinate validation remains. This supersedes the earlier
all-finite sphere-input contract. Added native NaN/bypass tests and extended the
8,192-case original geometry oracle with nonfinite radii (6,114hits).

Extended check_3dx_triggers.py compares decoded geometry directly against memory
loaded by original41d1e0:319files/2,053triggers,1,787spheres,266planes, exactly1
nonfinite radius. All266 plane resources resolve.2,009records satisfy original
loader activation gates;1,166mesh links. Loader activation is not trigger firing.
Only the existing bounded file-read hook replaces I/O; no geometry processing
is substituted. artifacts/trigger-geometry-corpus-oracle.json and
artifacts/trigger-sphere-nonfinite-oracle.json PASS. Native tests additionally
cover nonfinite planes, budgets, negative sphere radius, absent and unresolved
plane resources, preserved output on failure. Seven sanitizer tests and PS4
static archive build pass. Still needs mutable world trigger ownership, actor
geometry inputs and real effects before connecting CheckTriggers. Original Bob
script remains stopped there; no PS4 executable/package/hardware proof added.

### Original outer trigger pass

Implemented messiah_trigger_pass for4400b0 with explicit scene header14 count,
mutable node state/flags and next indices, actor188/header180 flags, shared camera
trigger index and camera1b0/1a8 values. Zero scene count returns without mutation.
Nonzero count clears actor188 bits2/4/2000 even for an empty chain. Head is always
visited; later flag2 nodes skipped. Before each visit clear trigger28 bit8000;
post-visit flag40 and nonzero hit retain camera override. Without such a hit,
unless actor180 bit2 is set, restore nonzero signedword30 distance and unsigned
word32 height from shared camera trigger, then clear the shared selection.

The inner43f720 behavior is a required callback for visited nodes, not a stubbed
world service. No original CheckTriggers script call is wired yet. Callback may
change fields but not topology/storage; failure leaves earlier effects committed,
as in script execution. Invalid chain/camera index and traversal budget are
preflighted before mutation. Cycles fail; no per-node allocation is needed.

check_trigger_pass.py passes4,096 complete original4400b0 comparisons with only
43f720 replaced by an explicit controlled-hit callback. Compares exact visit
order, every trigger state, actor flags, camera values and selected index across
random linked order, skipped nodes, zero count and signed restoration values.
This proves the outer pass, not actual trigger effects. Native tests cover cycle/
budget rejection before mutation, head flag2 handling, skipped state preservation
and callback failure with earlier effects retained. Seven sanitizer tests and
PS4 static archive pass. artifacts/trigger-pass-oracle.json.

Next implement43f720 effect branches and bind mutable nodes to loaded scene data.
Plane effects publish core8 bit2000000, trigger28 bit8000 and actor6c normal.
Sphere branches prioritize flags1,4,8,10,40 after geometry; actor188 masks800/1000/
4000 map to2/4/2000 with priority, only when linked animation is not already active
(or trigger2000 overrides). Interaction, animation propagation and camera setup
remain required. Bob still stops call35; no executable or hardware proof added.

### Trigger contact effects

Added messiah_trigger_contact, composing real sphere/plane gates with43f720
plane and ordinary/directional contact effects. Plane hits set actor8 bit2000000,
trigger28 bit8000 and copy first-plane normal to actor6c. Sphere branch8 marks
contact unconditionally after geometry; branch10 requires original extended
(facing8c*direction1c + facing80*direction18) - facing98*direction20 > double0.8.
Branch8 takes precedence over10. Original return remains1 after spherical
geometry passes even if direction prevents marking; it is not equivalent to
trigger28 bit8000. Plane result is actual crossing.

When marking sphere contact, trigger flags800/1000/4000 select actor188 bits2/4/
2000 in that priority. Linked animation's nonzero state suppresses this update,
unless trigger2000 is set. Core/trigger contact marks still occur. Missing message
payload on a selected-player trigger with flag200 and state8000 clears flag200,
including a stale state8000 on a geometry miss, matching the shared tail.

Reached interaction branches1/4, camera40 or actual message dispatch return-3,
with caller state and hit output preserved. These are unsupported effects, not
successful skipped operations. Geometric misses can legitimately succeed even
for an interaction trigger when no message tail is due. Native function stages
its field changes until completion; it does not reproduce partial side effects
on unsupported services. Debug print is not emitted. Mutable scene ownership,
full interaction/animation/camera effects and original Call35 wiring remain.

check_trigger_contact.py executes complete original43f720 for supported flag
combinations, with only4248f0 diagnostic print replaced.8,192cases/5,199hits PASS:
compares return, actor8/188, actor6c normal, trigger28/2a across linked-animation
suppression, priority, facing, NaN radius, stale trigger state and empty messages.
Native tests additionally ensure late-message/interaction failure rollback and
facing-failed hit semantics. Seven sanitizer tests and PS4 static archive pass.
artifacts/trigger-contact-oracle.json. Bob still stops CheckTriggers; no complete
PS4 executable, package or console gameplay proof added.

### Camera trigger entry and saved values

Added messiah_trigger_camera_enter for43fd81 after successful sphere geometry
and camera flag40 selection. Explicit7fdd80 override,7fdd84 transition, actor180
bit1 and7fdda4 lock gates reproduce early returns. Nonzero scene1a requires
43f120 camera-path evaluation and returns-3 unchanged; this takes precedence
over zero requested values. With no camera path, zero distance/height requests
leave those fields untouched. Signedword2c/2e become camera1b0/1a8 floats.

If shared5d2574 is absent, select current trigger and save existing camera values
only for nonzero requested components. Uses original double/SHLD/masked-shift
conversion including nonfinite/out-of-range floats, retaining low16 bits. Saved
distance30 is signed; saved height32 unsigned. If another trigger is already
selected, retain its index and saved fields while applying current requests.
The function uses the same mutable node/pass structs as outer restoration.

check_trigger_camera.py compares4,096 complete original43f720 runs through real
sphere geometry and camera branch, replacing only diagnostic4248f0 print. All
camera values, selected pointer/index and both nodes' saved words match across
independent gates, signed requests, existing selection and nonfinite camera
values. Native enter->second trigger->outer pass test verifies restoration,
including original negative saved height wrapping to unsigned65080. Tests also
cover locked gates, missing camera-path service and invalid index preservation.
Seven sanitizer tests and PS4 static archive pass. Evidence:
artifacts/trigger-camera-oracle.json.

This is the camera entry stage; contact dispatcher still returns unsupported for
reached camera service until composed by the world adapter. Camera-path evaluation,
interaction branches1/4, message payload service and mutable scene trigger ownership
remain. Bob is still stopped at CheckTriggers. No PS4 executable/package/hardware
proof added, and the full playable-port objective remains active.

### Nearest camera point, not path interpolation

Resolved43f120 called by trigger43fe46: this is nearest-camera-point selection,
not interpolation. It traverses scene64 through point0c links; each point is three
floats. Squared distance is (dy*dy+dz*dz)+dx*dx in extended precision. Initial
best distance is float809c34=100000000. Strict less-than selects points, so equal
distance retains first and exact distance10000 is excluded. Best distance stays
extended throughout traversal. Always sets global7fdda4 lock to1; if a point was
selected, copies its position to7fddd8/dc/e0, otherwise retains previous target.
This corrects earlier handoff terminology calling43f120 camera-path evaluation.

Implemented messiah_trigger_camera_nearest using bounded linked indices and
explicit caller-owned controls/target. Invalid/nonfinite input, cyclic chain and
exhausted budget preserve output. Finite coordinates required. No allocation,
interpolation or camera view matrix implied. The simple camera-enter stage still
signals-3 when scene camera count is nonzero; caller composition must invoke this
point-selection stage using actual scene list and actor position after entry
gates, instead of feeding dummy points or treating-3 as success.

check_trigger_camera_nearest.py passes8,192 complete original43f120 executions
without hooks: randomized linked order, empty lists, threshold-adjacent float
values and equal-distance opposite positions. Exact target bytes and lock state
match; independent controls preserved. Native tests cover retain/lock on no match,
first-tie behavior, cycle/budget rollback. Seven sanitizer tests and PS4 static
archive pass. artifacts/trigger-camera-nearest-oracle.json.

Next bind actual serialized16-byte camera records (header1a, after trigger and
header18 metadata) through original loader verification, then compose camera
services with mutable scene triggers. Interaction effects and full Call35 world
binding remain. Bob still stops CheckTriggers; no PS4 executable or hardware
proof added. Full playable-port objective remains active.

### Serialized camera points

Verified original41d310: header1a counts16-byte camera records, reads them after
header18's64-byte metadata, links each record0c to the following record and clears
the last link; scene64 becomes the head. Zero count returns without touching the
head. Added messiah_3dx_camera_points resolving both preceding variable trigger
payloads and fixed metadata. Returns owned native point coordinates and sequential
indices usable by messiah_trigger_camera_nearest. Empty output has count0; caller
chooses SIZE_MAX head. Does not interpret serialized pointer bytes as pointers.

Capacity, traversal budget, full spans and all finite coordinates are validated
before outputs/count are modified. Tests cover two points, fixed metadata skip,
capacity/budget failure, truncated list, nonfinite later point and empty list.
Extended check_3dx_triggers.py executes original41d310 with bounded file-read hook
and compares native positions, count, exact original pointers mapped to indices,
read span and head across all3193DX files. Existing2,053-trigger/geometry oracle
still passes. Only4camera points in3sets: Fact_17.3dx(2), Rlldg2.3dx(1), Stor_04.3dx(1).
Evidence artifacts/trigger-camera-assets-oracle.json. Seven sanitizer tests and
PS4 static archive build pass. No transforms/interpolation are added to points.

Camera data and selection stage are now available, but mutable scene ownership,
composition with entry gates/contact effects and interaction branches remain
before CheckTriggers wiring. Original Bob still stops call35. This step provides
actual game camera data, not PS4 executable/package/hardware proof.

### Linked trigger animation activation

Implemented messiah_trigger_activate_chain for complete43f1c0. Caller passes the
current trigger's next link; consecutive flag2 nodes are processed until the first
non-flag2 node (stop, not skip). Each node's mesh38->animatione4, if present,
receives byte0 state, word10 frame and byte2 mode. Arbitrary byte/word values are
preserved; no boolean normalization. Shared animation indices are supported and
receive the same ordered writes. Mesh-without-animation is skipped; missing mesh
is rejected instead of reproducing the original null dereference.

Native uses explicit links and a minimal animation field snapshot. Complete
chain/capacity/budget preflight preserves all animation fields on invalid mesh,
cycle, index or budget failure. Does not implement playback or infer mesh animation
availability. Added tests for missing animation, early termination, untouched
unreferenced state, full byte/word values and rollback on late invalid links.

check_trigger_activation.py executes original43f1c0 with no hooks in4,096 cases,
including random linked order, terminating node, empty chain and shared animation
references.15,478animation records changed; compares complete32-byte original
records with only the three native-owned fields substituted, proving other bytes
unchanged. artifacts/trigger-activation-oracle.json PASS. Seven sanitizer tests
and PS4 static archive pass.

Next compose this stage into43f720 interaction branches1/4 and supply actual
mutable mesh animation state from scene resources. Trigger geometry/contact,
camera stages and activation are now separately verified, but Call35 world
service remains unwired until its required ownership/effects are real. Bob still
stops CheckTriggers; no executable/package/physical PS4 proof added.

### Object animation resources and initial bindings

Resolved41db90: objecte4 nonzero marks a resource in header28's variable block
starting at geometry_end. Each animation is44-byte header + original word24
keyframe count times44-byte frames, followed by per-frame word26 channel arrays.
Each channel has8-byte descriptor then word2 times4-byte values. Object linkage
is distinct from the header18/64-byte metadata investigated earlier.

Added messiah_3dx_object_animation with immutable resource spans and native
initialized-field snapshot. Parent word18 resolves first matching objectd0 ID
(65535 absent); frame dword14 is mesh ordinal (ffffffff absent). Validates links,
all channel/value spans and budget before publishing output. State0/mode2/frame10/
ID1e preserved; original decrements word24, sets byte14=0 and byte15=low byte of
decremented count. Native retains original count separately from last_keyframe.
No serialized pointers are exposed as usable native pointers. Return1 explicitly
means no animation for this mesh; failure/absence preserves output.

check_object_animations.py executes complete original41db90 with only bounded
file-read replacement on319 files/13,559objects.2,078animations,36,722keyframes,
36,559channel descriptors verified: exact object mapping, parent and per-frame
mesh links, keyframe/channel/value pointers mapped to spans and initialized
fields. Data remains immutable. artifacts/object-animation-loader-oracle.json
PASS. Native tests cover budgets, invalid frame ordinal, truncated value data,
missing animation and byte/word preservation. Seven sanitizer tests and PS4
static archive pass.

Next mutable scene runtime can initialize object-animation state from these real
resources, associate trigger mesh links and compose previously verified activation/
contact/camera stages. Playback and interaction effects still require implementation;
Bob remains stopped CheckTriggers. No PS4 executable/package/hardware proof added.

### Owned trigger scene state

Added MessiahTriggerScene create/destroy and linked activation over real assets.
Owns mutable nodes, contact geometry snapshots, trigger mesh links, per-mesh
animation state/resource descriptors and camera points. Data/mesh descriptors in
source remain borrowed and must outlive scene. Allocation byte limit preflights
all arrays; per-item budget bounds each existing loader invocation (not a claimed
global work budget). Failed creation frees partial allocations and preserves
caller output. Stable arrays live until destroy; topology/counts are not for
external replacement.

Animation slots are indexed by mesh, with explicit present bits. Multiple triggers
referencing one mesh share one mutable animation; no-animation and no-mesh remain
distinct. Initial state/mode/frame comes from verified object animation reader.
Nodes own current flags/state and saved camera fields; contacts hold initial
geometry and require live node flags/state and animation reads during evaluation.
Do not use initiallyzero contact.linked_animation_active as live animation state.
Scene activation uses real owned links and previously verified43f1c0 stage.

Native ownership test loads a set with2triggers sharing1animation and1camera,
activates the linked node, then loads a second instance and proves independent
state, immutable input and exact byte-limit/budget failure behavior. Sanitizers
cover destruction/partial cleanup. check_trigger_scene.py loads/frees all319sets:
2,053triggers,2,078animations,4camera points; maximum owned arrays+struct25,383bytes
(excludes borrowed asset bytes and allocator overhead). Reports field/link mapping
and immutable source; underlying loader oracle remains separate original proof.
artifacts/trigger-scene-corpus.json PASS. Seven sanitizer tests and PS4 static
archive build pass.

Next run contact/camera/interaction passes against these owned arrays and actual
actor geometry, attach scene state to world registry and wire Call35. Full
interaction effects and object playback remain. Bob still stops CheckTriggers;
no PS4 executable/package or physical-console proof added.


### Composed owned-scene trigger pass

Added messiah_trigger_scene_check to compose the outer trigger traversal with
owned mutable nodes, live shared animation state, contact geometry, camera entry,
nearest-point selection and camera restoration. Caller still supplies actual
actor geometry/header flags and known camera controls. Selected camera indices
must belong to this scene; cross-scene camera ownership is not implemented.
The budget bounds each traversal independently. Report records visits, geometry
hits and the stopping node; hits need not imply an applied contact effect.

Unsupported reached interaction or message effects return -3. Earlier completed
nodes and the failing node's outer state-bit clear remain committed. Camera
message validation is deliberately staged before camera effects; unsupported
payload failures do not reproduce original partial side effects. No payload
handler, object playback, time advancement or world Call35 wiring is claimed.

check_trigger_scene_pass.py compares 2,048 cases against complete original4400b0
calling real43f720 and43f120; only diagnostic print is hooked. Checks actor core
and188 flags, node flags/state, saved camera fields, selection, camera values,
nearest target and lock. Cases include skipped nodes, live animation state and
camera entry/restoration. Interaction and message payload branches are excluded;
plane geometry has separate helper coverage, not this integration oracle.
artifacts/trigger-scene-pass-oracle.json PASS. Native ownership test now exercises
live animation suppression, contact flags, nearest camera and unsupported effect
failure. Seven sanitizer tests and PS4 static archive build pass.

Next implement interaction effects and attach owned scene state/real actor geometry
to world Call35. Bob's original script still stops at CheckTriggers. No PS4
executable/package or physical-console gameplay proof added.


### Contact-driven object animation activation

Owned scene evaluation now implements the non-spawning flag1 branch of43f720:
sphere hit marks contact, applies actor188 priority bits only when the linked
animation allows it, activates the directly linked animation if unsigned ID1e
matches signed trigger2e, and runs43f1c0 on following consecutive flag2 nodes.
Frame comes from live node word30 (including any camera save), not immutable
asset bytes. Direct activation preserves mode; chained activation writes mode1.
Shared animations retain the original final result and are read live by later
nodes. Plane priority and competing lower-priority flag bits are preserved.

Chain validation precedes animation writes. Native failure retains outer clear
and previous nodes, but does not claim original partial writes on malformed
chains or unsupported message dispatch. Flag1+2000 spawning and flag4 use-action
remain unsupported, as do actual message payloads and object playback.

Expanded complete4400b0/43f720/43f120 oracle to4,096 cases, also executing real
43f1c0. Only debug printing is hooked. Added direct ID match/mismatch (including
unsigned65535 versus signed-1), absent mesh/animation, shared activation chains,
coexisting priority bits, empty message tail, and comparisons of state/mode/frame.
Native tests cover chain validation failure, direct mismatch/match and wrapped
frame65529. All seven sanitizer tests and PS4 static archive pass. Report:
artifacts/trigger-scene-pass-oracle.json. World Call35 wiring, remaining interaction
services and physical PS4 gameplay remain outstanding.


### Shared object list required by use triggers

Investigated full427870 called by flag4 matching-animation branch. It searches
shared5b684c by object pointer alone, returns unchanged on duplicate, otherwise
allocates28 bytes and appends owner(first argument), object, optional position,
flags(fourth argument) and next pointer. Null position leaves original allocation
bytes uninitialized.427920 frees every node and clears the shared head.
This is not just an animation notification: code at42a314 iterates the list and
filters owner16/17 and objectcc flags;42aa4c temporarily detaches the shared list,
with restoration at42ac98. Its consumer remains to be integrated/researched.

Added bounded caller-owned MessiahObjectQueue with ordered first-insertion-wins
object identity, separate owner handle, flags and explicit position_known.
Handles must remain globally unique for live objects across scenes. Copied float
bits are not interpreted (NaN/inf preserved); absent position is unknown, not
an origin. Capacity failure preserves state; duplicate at capacity succeeds.
Clear resets count and retains caller backing storage. No dispatch or playback.

check_object_queue.py executes full original427870 and427920 with only allocator
and free hooks.4,096 insertions produce1,015 original allocations;43 clears
verify complete frees and head reset. Compares list order, owner/object/flags,
position bits, untouched absent-position bytes, duplicates and reinsertion.
artifacts/object-queue-oracle.json PASS. Native tests add capacity rollback,
copy ownership, duplicate preservation and clear/reuse. Seven sanitizer tests
and PS4 static archive pass.

Next attach this shared list using world object identities and implement flag4
trigger evaluation, including core4000/facing gate, matching animation activation,
core4000 consumption and linked activation. No flag4 success stub was added.
World Call35 still stops explicitly; no PS4 executable/package/hardware proof.


### Use-trigger evaluation with explicit shared object bindings

Added messiah_trigger_scene_check_objects, composing original flag4 use branch
with the owned object queue. Caller supplies queue, original actor234 owner
handle and globally unique object handles indexed by this set's meshes. Existing
check wrapper uses no bindings and returns -3 only if matching use activation
actually reaches queue insertion. No generated identities or fake queue service.
World registry ownership/Call35 binding is still pending.

On sphere hit, actor188 priority bits use the original live-animation/2000 gate.
Use requires core8 bit4000 and extended facing dot strictly greater than double
0.6. Matching unsigned animation ID1e against signed trigger2e marks core2000000
and trigger8000, starts state1/frame word30 without changing direct mode, queues
owner/object with absent position and flags0, then consumes core4000. Following
consecutive flag2 animations activate whenever use/facing gates pass, even on ID
mismatch or missing direct animation; then use bit remains set. Plane and flag1
priority still precede flag4, and combined camera flags retain outer-pass rules.

Native validation/unsupported-message errors are staged, not exact original
partial-write emulation. Queue insertion can persist if subsequent chain
validation fails; previous nodes and failing node outer clear remain committed.
Missing binding, invalid handle-array bounds and full queue fail explicitly.
Direction/facing must be finite when evaluated. No consumer/playback added.

Expanded full4400b0 oracle to8,192 cases calling actual43f720,43f1c0,43f120 and
427870. Only diagnostics and allocation are hooked.41 cases actually queue an
object, compared by owner/object/flags/order and absent-position status. Tests
include threshold-adjacent and general3D facing, competing flags, live animation
suppression, direct mismatch/absence, chained activation and consumed use bit.
artifacts/trigger-scene-pass-oracle.json PASS. Native tests verify missing binding,
full queue, duplicate insertion, wrong facing and mismatch still activating chain.
All seven sanitizer tests and PS4 static archive build pass.

Next bind real world actor geometry and scene-owned trigger/object identities to
Call35; spawning flag1+2000, payload messages, object playback and shared-list
consumers still need work. Bob's full script remains stopped at CheckTriggers;
no PS4 executable/package or physical gameplay proof added.


### World actor geometry adapter and Call35 service

Added explicit CheckTriggers callback to script runtime and world forwarding.
Original453010..45302e reads the current actor and actor234->1c and calls4400b0;
it does not decode any operation operands. Missing service remains an error.
Updated ctypes CallSub service layout for the new callback field.

messiah_world_actor_check_triggers validates actor/player handles and selected
scene token, then evaluates the owned trigger set using live world fields:
position18=positions[0], previous3c=positions[3], body radius=core.body_radius,
body Y=core.body_offset, facing80/8c/98=orientation[2/5/8]. Added owned body X/Z
and trigger normal6c, initially zero, matching allocation4452aa..4452ca. Header
copy442a85..442a91 writes body Y; SpawnAction already updates core radius/Y.
Possession44cb4e..44cb8c copies full radius/offset and remains unimplemented.
Trigger normal6c is distinct from collision publication normal1f4 in contact.

Adapter publishes core8, actor188 and trigger6c on success or partial visited
failure; state194 is untouched. Camera header flags come from the actual actor.
Caller still resolves actual scene owner, object identities/shared queue, player
and camera state; scene-token validation cannot prove a fabricated association.
No automatic scene registration/cross-scene camera restore or scheduler added.

Native integration test runs an actual Call35 operation through script/world
forwarding into this adapter and owned scene evaluation. Deliberately different
body X/Y/Z, orientation and previous-position slots catch mapping mistakes.
Covers sphere/directional hit, plane crossing/normal, ignored operands, wrong
scene, missing service and prior effects retained before later unsupported branch.
All seven sanitizer tests and PS4 static archive pass. Existing original CallSub
oracle also passes with updated service layout (artifacts/callsub-trigger-service-
oracle.json); that oracle is CallSub regression, not new Call35 geometry proof.

Next wire world_probe original-script service with retained trigger scene and
known camera state. Script camera fields use validity bits, so do not invent zero
camera defaults to bypass missing initialization. Full Bob diagnostic is still
at its prior CheckTriggers stop until that wiring is installed and rerun. Spawn
interaction/messages, object playback, shared object-list consumers, complete
world scheduler and PS4 executable/package/hardware gameplay remain outstanding.


### Original Bob script now passes CheckTriggers

Connected world_probe original-script diagnostic to retained owned trigger scene,
shared object queue and actual scene-token/mesh-index object identities. Scene
and queue live across all nested calls in this diagnostic and are freed before
borrowed source storage. Player is explicitly the single prepared diagnostic
actor; this is not original population/player-selection initialization.

Callback uses the script camera pair only when its validity bit is set. Critical
field mapping: trigger helper camera_distance names original1b0, which is script
camera.angle; camera_height names1a8, which is script camera.distance. Both are
read and published using those offsets, and override flag shares script controls.
Initial transition/lock0 are explicit diagnostic state. Unknown nearest target
stays NaN until actual point selection; no rendered view consumes that target.
Camera selection persists across calls; changing scene token fails explicitly.

Ran the real local City1/S1R4 set and Bob1439 program with the established command:
build/native-host/messiah_world_probe media/extracted/app/pc/city1.scn
media/extracted/app/pc/3dxprj media/extracted/app/Messiah.cmp 1439
media/extracted/app/pc/actors/bob/Mod/Test/bob.dcr
media/extracted/app/pc/actors/bob/Mod/Test/BOB.000max
media/extracted/app/pc/anim.idx media/extracted/app/pc/anim.dta 1 2 3
--script-probe 0 1
(use one shell command line). artifacts/world-original-triggers.log records:
world_triggers status0 scene56 visited16 hits1 queued0; reached a real geometry
hit, no object queue insertion. Full script advances from34operations107conditions
to35operations109conditions. Nested2134 now stops stage2 command110 operation178,
type4 Call0 atCMP6461074. Root still reports CallSub2134 command55/op65. Exit1 is
expected for this new unsupported service. AI queue and post-action586 pose still
complete; no sanitizer error observed. Seven sanitizer tests pass after rebuild.
This supersedes prior notes saying the Bob diagnostic stops at CheckTriggers.

Next Call0 maps through80aae0 to451640, calling44a0d0(actor,signedword8,
signedword10,0), without scalar resolution. Actual operands are4 and128. Initial
44a0d0 inspection traverses shared actor list5d25b0, constructs a point using
actor transform fields78..98, checks candidate type/scene-enabled and AI masks,
then distance; full effects remain to reconstruct. Do not replace this with a
success stub or silently assume no candidates. Full gameplay, spawned population,
object animation playback, PS4 executable/package and hardware test remain open.


### Correct world trigger facing column; Call0 research

Corrected a concrete adapter bug from eacb8ad: actor orientation begins at78,
not7c. Therefore original80/8c/98 are orientation[2/5/8], not[1/4/7]. Evidence:
constructor445388..4453a0 puts diagonal ones at78/88/98; existing original pose
oracles check_pose_end_rotation.py and check_pose_action_transform.py write the
whole matrix at actor78. The earlier world fixture matched the erroneous mapping
and did not independently catch it. Replaced it with distinct distracting values
in the wrong column and positive/negative directional tests for all three axes.

Seven sanitizer tests and PS4 static archive pass. Reran real Bob diagnostic:
artifacts/world-original-trigger-facing.log. CheckTriggers still visits16/hits1,
status0; full script still stops Call0 CMP6461074 after35operations109conditions.
No claim that its one hit specifically exercises directional triggering.

Call0 /44a0d0 next implementation evidence (not implemented yet):
- Handler451640 passes signedword8, signedword10, NULL exclusion. Actual4,128.
- List5d25b0 links actor270. Skip self; candidate byte18d must contain full
  requested mask; candidate234 scene must exist and byte16 be nonzero.
- Observer AI258->160 is read. For nonplayer observers, candidate AI168 mask
  if nonzero must overlap it. Candidate without AI passes this filter.
- Search point from actor matrix78, height50 (100 if mask exactly160):
  x=posX-20*m0-65*m1+height*m2;
  y=posY-20*m3-65*m4+height*m5;
  z=posZ+20*m6+65*m7-height*m8; each point component spills double.
- Initial best squared distance14400, strict less; equal ties retain first.
  Mask bit10 or exact160 also compares pointY+65 and takes smaller distance.
  Distance spills double. Excluded pointer argument is NULL for Call0. Height
  adjustment flag is assigned before exclusion check (relevant to other callers).
- No candidate returns without actor effects. Selected candidate requires actual
 42b0d0 kind1 ray from float-spilled query point (including65 adjustment) to
 candidate position. Nonzero query flags block subsequent effects.
- Clear ray allocates candidate228 vector and22c matrix if absent, resets vector
  zero and matrix identity. Then header category0d drives behavior, including
  actor25c counters, header119 increments, globals71451c/714524, runtime186 bits,
  core/header flags, actor230 possession chains and4479b0 attachment service.
  Some branches invoke4466f0 and4465a0. These services are not reconstructed.
Implement actual ordered selection and ray service before effect branches;
never turn a selected candidate into an unconditional successful no-op.


### Call0 ordered interaction selection

Added messiah_interaction_select, reproducing44a0d0 through44a314 before ray or
actor effects. Inputs are actual ordered actor-list snapshots, observer/excluded
handles, position, actor78 matrix, observer AI160 class, player identity and
signed type mask. Candidate snapshots carry type18d, scene presence/enabled16,
AI presence/mask168 and position. Finite used inputs and bounded count required;
output stays unchanged on failure. No world identities or scene state invented.

Uses original offset search point, strict14400 squared-distance limit and first
tie retention. Point and distance spills match original double precision while
intermediate math retains extended precision. Alternate +65Y distance preserves
original spilled X/Z differences. Raised flag updates before exclusion even if
the closer candidate is excluded; selected index/best distance then remain old.
Negative/full-width masks use signed comparison against candidate byte type.
No selected candidate is SIZE_MAX, not a simulated actor.

check_interaction_selection.py executes original44a0d0 to44a314 with no hooks,
comparing exact point doubles, distance, chosen actor and height flag over8,192
cases.1,627 select a candidate;325 set raised. Self, missing/disabled scenes,
player AI bypass, candidate masks, exclusion and multiple ordered candidates
included. artifacts/interaction-selection-oracle.json PASS. Native tests cover
exact120 cutoff,119 tie, exclusion-height behavior, class mismatch/player bypass,
capacity budget and invalid-input preservation. Seven sanitizer tests and PS4
static archive pass.

Not yet wired into Call0: next compose actual kind1 scene ray, then attachment/
resource/counter effects; use real world registry and scene-enabled state. The
original Bob run remains at Call0 until those services are wired and tested.
No object mutation, complete interaction, PS4 package or hardware gameplay claim.


### Call0 visibility gate service contract

Added messiah_interaction_probe composing actual selection with the original
44a31e..44a3a7 ray gate. It requests kind1 from the observer's actual scene to
selected candidate position. Start coordinates first spill double point to float;
raised selection then adds65 to the rounded Y and spills again. Any nonzero
collision flags block effects, including high-bit flags. No candidate requires
no ray; a selected candidate without a ray service returns-3. Service errors
propagate and preserve output (external callback side effects are not rolled back).

Result.ready means selected and clear, NOT completed interaction. It must lead
to real attachment/counter/actor-effect stages. No success stub was added for
those stages, and Call0 is not yet wired into the Bob script diagnostic.

Extended check_interaction_selection.py: after comparing original selection at
44a314, resumes real code to44a3a7, hooking only42b0d0 to capture scene/kind/start/
end and inject controlled collision flags. Native callback must receive exactly
the same float bytes and produce the same BH readiness.8,192 cases,1,627 selected,
466 clear/ready;325 raised. Original selection still runs without hooks. This is
ray contract/gate proof, NOT a test of actual geometry inside42b0d0. Report:
artifacts/interaction-probe-oracle.json PASS.

Native tests cover missing service, absent candidate skipping callback, rounded
raised start, high-bit blocking and callback failure preserving prior output.
All seven sanitizer tests and PS4 static archive pass.

Next add world adapter with actual ordered handles and scene-enabled metadata,
observer AI160 and candidate AI168, then invoke existing world_move kind1 ray
with shared collision carry and actual workspaces. Existing world_actor.c
search_ray demonstrates the world_move setup but reduces flags to boolean;
interaction adapter must retain full flags. Effects remain pending if ready1.
No change to original Bob stop at Call0, no PS4 executable/package/gameplay proof.


### World interaction probe and original Bob Call0 progress

Added messiah_world_actor_interaction_probe with explicit ordered live handles,
player identity and real scene registry. Reads current position/type, AI160/168
and actor78 matrix. Validates handles, duplicate actors, scene association and
snapshot memory/work budgets. Candidate scene-enabled metadata comes from actual
registry entries; unknown scenes fail. Selection then uses kind1/mode0/iterations1
world_move with real workspaces, full collision flags and staged shared carry.
Output/carry commit together only on success; actors are not mutated here.
ready1 still requires unimplemented interaction effects, not a success claim.

Runtime Call0 now forwards raw signedwords8/10 (mode/mask) without scalar lookup.
World script forwarding and ctypes CallSub layout updated. Host script service
uses its actual single-actor registry; it returns success only for absent/blocked
candidate and fails explicitly when ready1 requires effects. Does not fabricate
missing actors or claim original population is present. The original diagnostic
still contains only its single prepared actor.

Ran City1/Bob1439 established --script-probe 0 1 command. Local report
artifacts/world-original-interaction.log: Call0 mode4 mask128 finds no candidate,
flags0 ready0. CheckTriggers still passes. Full script advances to37operations,
109conditions, next failure query103 mask1, nested2134 stage1 command113; root
CallSub2134 command55/op65. Exit1 expected for this missing query. This run casts
no interaction ray and does not prove gameplay interaction with another actor.

Native tests: signed negative raw operands despite variable-reference flags,
missing/rejected service; ordered world snapshots, disabled scene exclusion,
duplicate handles, budget failures; selected ray into explicit unloaded scene
passes with no collision, while marked-loaded missing geometry fails atomically.
These world fixture tests do NOT constitute loaded-geometry occlusion proof.
Seven sanitizer tests and PS4 static archive pass.31-case original CallSub
regression passes after service-layout update (artifacts/callsub-interaction-
oracle.json). Selection/ray contract retains its separate8,192-case evidence.

Next query103 dispatch80a3b0+103*4 ->44f256. Input mask-1 returns whole u32
4fdb18; otherwise tests1<<(mask&31), returns original mask if set,0 if clear.
No clearing write. Investigate shared global ownership/writers before adding
snapshot: camera controls already reference4fdb18, so avoid creating divergent
copies or assuming its meaning from a name. Interaction effects, loaded-geometry
integration test, population, scheduler and PS4 executable/package/gameplay remain.


### Shared script flags query103 and Call135

Corrected investigation ambiguity: query103 reads4fdb18; camera override distance
is7fdb18, a different address. No camera-code change or shared alias needed.
4fdb18 is initialized from1<<descriptor index at443789..4437a8, restored from
save+30 at443824..443829, and changed by Call135 at456540. Other writers remain
in startup/menu/load paths; no level/save initialization is inferred here.

Added owned game.script_flags with validity and setter; query103 returns whole
raw signed32 bits for mask-1, otherwise tests1<<(mask&31) and returns the original
mask on hit,0 on miss. Index0 always returns0 even when bit0 is set. Reads do not
consume state. Call135 raw word8 mode8/36 ORs bit(signedword10&31) and writes
signedword10 to owned last_script_flag (original5ce310);mode38 clears only the
bit and retains last value; other modes are no-ops. Actual mutations need known
flag state. World query and script callback share this owned game object; no
external-query fallback masks unknown snapshots. Last-index validity is separate.

New optional final world_probe positional argument supplies explicit script-flags
snapshot: --script-probe COUNTER AI_SEED SCRIPT_FLAGS. Omission keeps it unknown.
Extended argument count must preserve AI initialization (argc>=15). This is a
diagnostic snapshot, not proof of new-game defaults or save restoration.

check_script_flags.py executes full original query103 and full456540..45ea56
Call135 handler, no hooks:8,192 reads plus8,192 mutations PASS. Covers high bits,
negative/masked indices, signed returns, unconsumed state, OR/clear/no-op and last
index retention. Native tests include unknown-state errors and actual world VM
read/write sharing between two actors, raw operand flags and last-index side
effect. Seven sanitizer tests and PS4 static archive pass. Updated ctypes Game
and Calls layouts;31 CallSub cases and32,768 cheat query regressions also pass.
Reports remain local: script-flags-oracle.json, callsub-script-flags-oracle.json,
cheat-script-flags-oracle.json under artifacts.

Reran original City1/Bob1439 diagnostic with --script-probe 0 1 0 and0 1 2.
Both pass CheckTriggers, Call0 and query103, now stopping query27 mask20 in
nested2134 stage1 command132. Flags0:37operations128conditions;flags2:
38operations128conditions, demonstrating different script path. Logs:
artifacts/world-original-flags-0.log and world-original-flags-2.log. Exit1 expected.
These snapshots are explicit test scenarios, not asserted original game state.

Next query27 table80a3b0+27*4 ->44e527 directly returns shared4fdb1c, ignoring
mask. It is the descriptor index that seeds4fdb18 on new-level initialization
and is restored separately from save+28. Represent a known independent index;
do not derive it from a mutable flags mask. Full interaction effects, population,
object playback, scheduler and PS4 executable/package/hardware remain unfinished.


### Shared level index query27

Owned game.level_index is an independent known snapshot of original4fdb1c.
Query27 ignores its mask and returns all32 bits as signed32, without consumption.
Unknown index fails without external-query fallback. World setter and VM query
share the game snapshot across actors. Script flag changes do not change index.
The isolated descriptor initializer sign-extends the signed descriptor byte and
sets flags to1<<(index&31), matching443789..4437ae for these two outputs only.
Other global resets in that original range/function are not implemented here;
this is not a complete level initialization or save restore service.

world_probe accepts optional final level-index after script-flags:
--script-probe COUNTER AI_SEED SCRIPT_FLAGS LEVEL_INDEX (raw decimal u32).
Omission remains unknown. This independent diagnostic snapshot does not infer an
index from flags, nor claim the supplied values are actual City1 startup state.

check_level_index.py: full original query27,8,192 arbitrary index/mask cases;
all256 signed descriptor bytes through original initialization stage, PASS.
No hooks. Report artifacts/level-index-oracle.json. Native tests cover unknown
state, signed high bits, independent flags, and two-actor VM ownership. Updated
ctypes layouts; prior script-flags oracle8,192reads+8,192mutations passes again.
All seven sanitizer host tests and PS4 static archive pass. No PS4 executable,
package or hardware gameplay proof.

Actual City1/Bob1439 diagnostic --script-probe 0 1 0 0 now reaches41operations,
135conditions, then nested2594 stage2command0operation0: type4 Call9 at CMP
6372554 (root CallSub2594 command59operation71). Explicit index20 instead reaches
37operations129conditions, nested2134 command132operation200 type32CallSub2154
at CMP6462482. Both expected exit1; logs world-original-level-index-{0,20}.log.
Next investigate original Call9 and its actual operands/state ownership. Full
interaction effects, actor population, object playback, scheduler and PS4
executable/package/hardware gameplay remain unfinished.


### Call9 AI aim and query95

Call9 dispatch451a30..451b1e resolves signed words8/10 using scalar selectors1/2,
converts first via original double/exponent/masked-shift integer conversion and
passes second as float. Both must resolve, although helper44cc60 never reads its
second argument. Actual Bob operation at6372554 has flags0,mask152,second10000.
Native VM callback preserves this evaluation contract; missing service fails.

Implemented full44cc60 helper: clear actor254 angle first; without AI retain248
position. With AI+1c target copy target18 position and AI+38 angle, bypassing type
mask and contacts. Otherwise walk ordered AI contacts (BC entries, countB8), skip
null/nonoverlapping actor18d type, and copy each matching position; LAST match
wins. Compute float-stored XZ delta(observer-target) and facing(matrix80,-98),
normalize facing only if abs(matrix8c)>double0.01, always normalize delta, then
original44df80 supplemental angle. Reuses already verified collision math.
Finite-math validation/budget errors are atomic in native helper, unlike original
unchecked partial writes; target position/angle copies preserve raw float bits.

World actor owns aim248/254 (allocation zero), adapter resolves live contact
handles and explicit AI+1c target handle, uses live AI+38. No invented target
acquisition or population. Diagnostic passes explicit no-target only with one
prepared actor. Query95 dispatch44f125 returns converted actor254, ignores mask;
world VM reads this owned aim before external queries. Pointer slots remain zero.

check_ai_aim.py executes full original44cc60 INCLUDING actual420090 and44df80,
without hooks:8,192 exact-output cases PASS, covering no-AI, target bypass, null
contacts, last-match ordering and conditional normalization. Also8,192 full
query95 finite raw-float-bit cases PASS, including huge/subnormal/negative values.
Report artifacts/ai-aim-oracle.json. Native tests cover real world contact/target
mapping, missing target failure, shared VM query, actual Call9 forwarding, and
failure resolving unused second operand. CallSub31cases regression PASS after
callback ABI update (artifacts/callsub-ai-aim-oracle.json). Seven sanitizer host
tests and PS4 static archive PASS; no PS4 executable/package/hardware proof.

Actual City1/Bob1439 --script-probe 0 1 0 0 passes Call9(mask152) and query95,
now42operations137conditions. Next failure nested2594 stage2command6operation5,
operation type22 at CMP6372906 (the generic logger's call1064514355 is operand
bits, NOT a Call ID for type22). Root CallSub2594 command59operation71. Expected
exit1, artifacts/world-original-call9-query95.log. Investigate original type22
handler and operands next. Full scheduler, actor population, interactions,
object playback and PS4 executable/package/gameplay still pending.


### Type22 model-node rotation decay

Original dispatch80aedc+22*4 ->45b400, match branch45fa40. Instance actor10->18
is an ordered list of68-byte overrides: modeword0,nodeword2,angles4/8/C,
rotation matrix10..3f,next40. Empty list returns BEFORE resolving any operands.
Otherwise signedword2 resolves selector2 and original masked-shift integer
conversion, compares full result with unsigned nodeword2, first match only.
No match skips factor. Match resolves float4 selector1, multiplies all angles,
rebuilds matrix via420c40, then removes entry iff all stored angles strictly
within(-1,+1). Equality at either limit retains entry. Duplicates retain order.

Added bounded caller-owned MessiahModelRotations array, stable removal by
compaction, shared helper with scalar scope. Model instance owns/free its array,
starts empty as original instance constructor. World VM type22 routes to actual
instance with active scalar scope; no guessed model/list snapshot. Native error
checks are atomic and reject nonfinite rotation math; original unchecked writes
are not claimed for errors. No allocator is called for removal in array form.
Instance view fields appended to preserve existing ctypes field offsets.

Skeletal application of nonempty overrides and operations creating them remain
unfinished. World pose update now explicitly fails(-4) with nonempty overrides
instead of silently dropping them. Actual Bob diagnostic currently has the
constructor-empty list and passes this operation legitimately. This is not proof
of animated joint-override playback. Later work must implement original override
composition and type20/21 creation/removal before nonempty lists can render.

check_rotation_scale.py:8,192 full original45b400..45ea56 executions, includes
actual44d990 resolver and420c40 rotation, only free hooked; exact angles/matrices,
local/global/immediate operands, empty/missing/duplicate and strict threshold
cases PASS.612 removals,2110 changed arrays. Native tests cover budget/failure
atomicity, lazy operand reads, threshold equality, stable order, and actual world
VM mutation of an owned instance. CallSub31cases and model-instance allocation
regressions PASS. Seven sanitizer tests and PS4 archive pass. Reports local:
rotation-scale-oracle.json,callsub-type22-oracle.json,model-instance-type22-oracle.json.

City1/Bob1439 --script-probe 0 1 0 0 now52operations143conditions, reaches
nested2777 stage2command25operation18, type17 query23 mask-1 at CMP6292230.
Root CallSub2777 command60operation72. Expected exit1; world-original-type22.log.
Next inspect query23 ownership and original getter. Scheduler/population,
interaction effects, object playback, PS4 executable/package/gameplay unfinished.


### Ground and history queries23/47/42

Query23 dispatch44e49d sign-extends actor176 and ignores mask. World already
owns this as ground_distance, written by apply_ground_motion from verified ground
response and initialized zero at allocation. Routed query23 through world contact
query service to this same field, no new snapshot/default. Native test covers all
65,536 signed16 values, actual ground-response result990, and VM assignment of
negative value without external fallback. Synthetic landing script now includes
query23 alongside18/44/26 (four operations, checker updated).

Query47 dispatch44e96f: when unsigned actor19e feet_radius nonzero, converts
(float actor1b0 feet_offset - radius) via double-spilled original x86 masked-shift
integer conversion. Otherwise returns negative unsigned body_radius19c. Mask is
ignored. Reads live actor.core (including SpawnAction changes). Refactored the
existing ground integer conversion to share full32 bits and preserve its16-bit
wrapper; no arithmetic change to ground response. Extended check_actor_queries.py
passes15,360 comparisons across15queries, including1,024 query47 cases with finite
raw-float bits; original previous-action reads remain1,024. Ground response8,192
cases still PASS (fallback ray is the pre-existing supplied-result hook).

Query42 dispatch44e923 reads actor0c & mask. World already owns previous_core_flags,
updated by finish_motion; VM now reads that history, not current core flags.
Native VM high-bit regression checks signed output and no external fallback.
No full scheduler/tick timing is implied by making these owned fields readable.

Eight actual SCNs:960 diagnostic movement steps and32 VM contact-query operations
PASS (world-motion-query23.json). Seven sanitizer host tests and PS4 static archive
PASS. Reports also actor-queries-height-oracle.json and ground-response-height-
oracle.json. No executable/package/hardware gameplay verification.

City1/Bob1439 --script-probe 0 1 0 0 progresses through nested2777/2760 to root
program83 command137operation152,64operations177conditions. Next query17 mask-1
in type17 assignment at CMP4859955. Expected exit1; local log
world-original-ground-history-queries.log. Earlier interim query23/query47 logs
preserved. Next inspect query17 ownership/writers. Scheduler, population, node
rotation composition, interaction/object playback and PS4 runtime remain pending.


### Query17 live animation frame

Original44e392 reads model actor10->8->word1c node_count. Nonzero reads signed
actor16a (high16 of packed phase168). Zero reads signed16a of actor268, one hop
only; it does not recursively inspect that actor's model or query. Mask/fractional
bits ignored. Missing original268 dereferences null; native explicitly fails.

Added frame-query helper and world route using actual immutable model node_count
and live playback.phase, no duplicated frame snapshot. New owned animation_source
handle represents original268 (allocation zero); only consulted for zero-node
models. This representation does not implement link creation/attachment or linked
actor scheduling. Existing spawn remains unlinked; no inferred fallback to self.
No animation_ready check: original can read allocation-zero phase before playback.

check_frame_query.py executes full44e1f0 query17 without hooks,8,192 own/linked
cases PASS, including signed high16, arbitrary fractional bits/masks and invalid
unused links. Native covers all65,536 high-word patterns; actual pose update then
frame1; VM own-phase read and zero-node model reading a second actor's phase;
missing source fails without altering output. Seven sanitizer host tests and PS4
static archive pass. Oracle report artifacts/frame-query-oracle.json.

City1/Bob1439 --script-probe 0 1 0 0 now70operations178conditions. Stops root
program83 command139operation159, type6 at CMP4860243. Expectedexit1, local log
world-original-query17.log. Dispatch80aedc+6*4 ->458cc0..458d67: resolve floats
op4/op12/op16 with scalar selectors1/2/4, add to actor150/154/158 respectively.
Actual bytes066000000000000000000000000044420000484200000000ae15000000000000:
flags60, literalX0, globalY49/globalZ50. World already owns animation_velocity[3]
(original150), consumed by root-motion calculation. Next implement type6 addition
with full operand resolution and shared live motion state, not a diagnostic stub.
Full scheduler, population, interaction/object playback, node overrides and PS4
executable/package/hardware gameplay remain incomplete.


### Type6 animation velocity addition

Implemented full458cc0..458d67 operand/add contract: float op4/op12/op16 resolve
with selectors1/2/4 against active scope, then add to actor150/154/158 with x87
extended intermediates and float output stores. All operands resolve before any
write; failed native operand lookup preserves velocity. No clamp/damping added.
World callback mutates existing animation_velocity, consumed by update_pose's
root-motion stage and cleared by existing finish_motion. Physical velocity13c is
separate. VM missing-service failures remain explicit; Calls ctypes updated.

Native integration replaces a direct test velocity assignment with real type6 VM
execution, then actual world pose update: Xvelocity5 gives requestedX6 from X1.
Regression checks late operand failure leaves all components unchanged.
check_velocity_add.py executes original458cc0..45ea56 including44d990 without
hooks:8,192 cases PASS, local/global/immediate/CallSub parameters, integer/float
storage and exact float outputs. CallSub31cases also PASS after ABI change.
Seven sanitizer tests and PS4 static archive PASS. Reports velocity-add-oracle.json
and callsub-type6-oracle.json stay local. Not a complete scheduler/gameplay proof.

Actual Bob City1 --script-probe 0 1 0 0 now71operations179conditions, passes type6.
Next nested2596 stage1command1, rootCallSub2596 command140operation160 atCMP4860307.
Added bounded decoded-condition fault logging: compare35,flags00,left4,right6.
Thus next blocker is unsupported comparison code35, not a missing integer query
(the current code resolves query4 then scalar_condition rejects code outside1..6).
Investigate original full condition interpreter before extending comparison codes.
Expectedexit1, artifacts/world-original-type6.log. Full scene scheduling, actors,
interactions/object playback, node overrides and PS4 executable/hardware pending.

Environment: zsh heredocs and compiler temporary writes hit /tmp disk quota despite
3.2GiB filesystem availability. Project volume had375GiB free. No data deleted.
For subsequent multiline work use exec_command shell=/bin/bash,login=false, and
export TMPDIR="$PWD/artifacts/shell-tmp" before builds. Rebuild then succeeded;
the failed heredoc attempts did not modify source. Temporary directory is ignored.


### Bitmask condition codes7/8/9/35

Original44d510 table80a26c confirms code35->44d802 and code7->44d5c5 both
return raw32-bit AND after converting the two float operands with original
float->double/exponent/SHLD/masked-shift conversion. Native preserves the signed
result, including high-bit negative values, rather than normalizing to1. Traversal
already treats any nonzero result as true. Code8->44d66e tests(left&right)==right;
code9->44d744 tests(left&right)==0. Zero right mask yields true for8 and9.
Existing1..6 unordered comparison behavior unchanged. Other codes remain rejected
by native API; original unused10..34 table slots returnfalse, not implemented here.

Added converter using unsigned arithmetic, avoiding out-of-range float-to-int C
casts. No condition input/state mutation. Existing runtime query4(mask6) path now
passes actual comparator35. Extended check_scalar_conditions.py covers10codes,
1,225pairs including signedzero/subnormals/extrema/infinity/quiet/signalingNaNs
and randomized raw bits:12,250 exact original44d510 results PASS. Extended whole
scalar runtime oracle:300programs through original461460, no stubs, PASS; includes
zero masks and high-bit negative AND driving branch execution and assignments.
Native tests cover all-right asymmetry, none/zero, nonnormalized4 and negative
highbit. All seven sanitizer tests and PS4 archive PASS. Reports local:
bit-conditions-oracle.json and bit-conditions-runtime-oracle.json.

Bob City1 --script-probe 0 1 0 0 now77operations181conditions. Next nested2596
stage2command19operation18 type12 atCMP6371702; root CallSub2596 command140op160.
Expectedexit1, world-original-bit-conditions.log. Type12 table80aedc+12*4 ->459170:
resolve SIGNED INT32 op4 selector1, SIGNED WORD op8 selector2, SIGNED WORD op10
selector4, add respectively to actor60/64/68 with float stores. Unlike type6,
original commits each component before resolving the next. Actual op flags02,
all literal operands0: second reads local/parameter index0. Need establish owned
Euler-angle60 state and when it updates orientation before implementing; avoid
changing animation_velocity150 or physical_velocity13c. Full scheduler/actor
population, interactions/playback, node overrides, PS4 executable/hardware pending.


### Type12 pending rotation producer

Implemented459170..459211: signed int32 op4 ->float ->selector1; signedword8
->float ->selector2; signedword10 ->float ->selector4. Each resolved double adds
to actor60/64/68 respectively, with extended addition and float store. Commits
sequentially: if a later native operand lookup fails, earlier components remain
updated, matching original write order rather than imposing atomicity.

World owns rotation_delta[3] initialized zero, distinct from orientation78,
animation_velocity150 and physical_velocity13c. VM callback mutates this live
pending state. Native test runs actual type12 VM and verifies pending rotation,
unchanged velocity, and pose refusal(-4) without mutation while rotation pending.
This guard is required until the orientation stage consumes pending rotations;
no silent pose success drops a nonzero script rotation. No camera state guessed.

check_rotation_add.py runs full459170..45ea56 including44d990 without hooks:
8,192cases PASS, signed int32/word literals, local/global/parameter references,
integer/float tables, selector precedence and exact floats. CallSub31cases PASS
following Calls ABI update. Seven sanitizer host tests and PS4 static archive
PASS. Local reports rotation-add-oracle.json and callsub-type12-oracle.json.

Original consumer identified:4618b7 tests60 then462d05 tests64/68 against zero;
nonzero ->4618cc saves orientation translation9c/a0/a4, builds420c40 Euler matrix,
then type20/runtime186bit10 selects matrix108 or alternate462183. Ordinary actor
uses420220(delta,orientation78) at4619c9 and restores saved translation after
matrix store. Player(global715398) subtracts pending angles from camera globals
7fdde8/ec/f0 at462ccf.461a70 clears60/64/68; allzero skips directly461a7b. This
stage occurs after447db0/447870 and before4492d0 pose binding. Full application,
its type20 alternate, owned player/camera integration and scheduling remain
unimplemented; PRIORITIZE implementing this consumer over merely accepting more
script producers, then remove the nonzero guard only with evidence.

Actual City1/Bob1439 --script-probe 0 1 0 0 passes type12 (pending remainszero
in this scenario), reaches79operations183conditions. Root program83 command207
operation230 now type4 Call1 atCMP4865255. Expectedexit1; world-original-type12.log.
Post-script pose succeeds status0/action586/nodes25, but this is a diagnostic
follow-up after script failure, not full tick/gameplay. Full actor population,
interactions/playback, overrides and PS4 executable/hardware remain incomplete.


### Pending rotation consumer4618b7

Implemented full isolated4618b7..461a7b orientation/camera stage, including
462183 (type20 initial matrix108 copy),462ccf(player camera),462d05(zero path).
Finite delta zero leaves ALL state unchanged. Otherwise420c40 creates delta
rotation and420220 composes it with orientation78 for ordinary actors; type20
uses alternate108, copying orientation first when runtime186bit10 was clear,
then sets that bit. Saved orientation78 translation9c/a0/a4 is restored into the
selected destination even when alternate108 previously had different translation.
Player subtracts delta from explicit camera7fdde8/ec/f0. Applied delta60 clears
only after successful composition/camera update. Native failure is atomic and
rejects nonfinite inputs/results; original unchecked exceptional cases not claimed.
Reuses byte-verified pose_compose and collision_rotation; no new trig approximation.

World owns rotation_alternate[12] (original108) and exposes explicit
messiah_world_actor_apply_rotation(world,handle,is_player,camera). Camera belongs
to caller and must be known for nonzero player rotation; no guessed global defaults
or detached camera snapshot stored in actor. Nonzero pending-pose guard remains
intentional: caller must run orientation stage before pose, then guard succeeds.
The complete scheduler still must split/order clock,447db0/447870,orientation,
4492d0 binding and later physics; this API is not itself a full actor tick.

check_rotation_apply.py:8,192 full original stage executions, no hooks, includes
actual420c40/420220 and both alternate/player branches; exact flags/matrices,
translation/camera/delta PASS.4,140 special-type cases,4,096 player cases. Native
unit test covers no-op without unused services, missing player camera rollback,
first and repeated alternate application. World integration executes type12 VM,
verifies pose blocks pending state, applies player rotation/camera, then pose
succeeds and movement direction changes. Camera100->10 from delta90; test then
restores its fixture. Seven sanitizer host tests and PS4 static archive PASS.
Report artifacts/rotation-apply-oracle.json local. No rendered camera/PS4 proof.

This resolves the producer-only limitation recorded above for type12's isolated
rotation stage. Actual Bob diagnostic last stopped Call1 atCMP4865255,79ops183
conditions (world-original-type12.log); no new original-script run was needed
because diagnostic wiring unchanged and its pending delta waszero. Next inspect
Call1 and ownership/effects, while preserving scheduler/player-camera integration
as outstanding. Full population, interactions/playback, node overrides and PS4
executable/package/hardware gameplay remain unfinished.

### Call1 empty attached chain and completed single Bob script probe

Original451680 passes only raw byte op8 to44ac10; opflags/byte9 and scalar
resolution are irrelevant. Added attached_actors callback and owned world
attached_next handle (original230). Empty chain returns unchanged for every
byte mode, including3 whose trailing interaction requires a detached actor.
Nonempty chains fail explicitly before mutation: model initialization, mode0
nested scripts/clock/orientation, detachment, collision and deletion remain
unimplemented. This does not infer that a populated scene has empty chains.

Validation: check_attached_empty.py executes original handler and44ac10 with
all256 modes, randomized actor bytes and nonzero ignored fields, no hooks;
unchanged actor and restored stack PASS. Native VM tests verify raw byte
forwarding, missing service failure, world empty success and live-chain failure.
All7 host sanitizer tests and PS4 static archive pass;31 CallSub comparisons pass.
Original City1 Bob probe with explicit counter0/AIseed1/scriptflags0/levelindex0
now returns0:80 operations,192 conditions; action586 pose25 nodes succeeds.
Evidence: artifacts/world-original-call1.log and attached-empty-oracle.json.
This is one script invocation in a single prepared actor diagnostic, not a
populated world tick, executable/package or physical PS4 gameplay.

Next: compose an explicitly bounded repeatable actor tick using verified stages
and original ordering; record state across successive original script invocations.
Do not hide absent linked actors, interaction effects, scene activation, object
animation or full population behind successful empty diagnostics. Call1 mode0
nonempty chain44afa0 propagates root flags/188 then invokes461460,447db0,
447870,4492d0, increments214/190, and may delete a negative-ID actor.

### Persistent original-script reentry diagnostic

world_probe --script-probe accepts optional final script-repetitions (1..10000)
after counter/ai-seed/script-flags/level-index. Default1 preserves the successful
single invocation. Repeated runs keep the same actor/local/global storage,
subroutine cache, AI timers/queue, camera, triggers and object queue. Each
successful script dispatches the existing explicit AI work and pose stages;
failed scripts stop immediately without subsequent AI/pose work. Reports show
iteration, action, animation phase and active_time. This is script reentry,
NOT a complete actor tick: clock counters are frozen, physical motion/history
are not run between iterations, and original pre/postscript scheduler stages
remain absent. Nonzero pending rotation still fails via the pose guard.

Actual Bob with final arguments0 1 0 0 120: first invocation succeeds80ops192
conditions, action586/phase0; second fails after2ops4conditions at rootprogram83
command4 operation2, Call126 atCMP4850381. This is not120 successful frames.
Single invocation still returns0. Invalid repetition0/10001 returns2 before
loading resources. Seven sanitizer host tests PASS. Evidence:
artifacts/world-original-single.log, world-original-reentry.log,
script-reentry-validation.json. Only host diagnostic changed; no new PS4 proof.

Next Call126 research (not implemented): handler4561e0 ignores all operands,
calls450120(actor). It compares abs(float actor1b4) strictly greater than double
0.0001 (80a7f8); unordered/less/equal skips. If greater, calls44c2d0(actor,0,0,
-actor1b4). This helper rotates old offset1ac/1b0/1b4 with previous matrixa8
via467020; adds supplied delta to offset with float stores; rotates new offset
with current78. Start = position30 + old rotated offset, end = position18 +
new rotated offset (float stores). Copies actor1d0 to shared5b19c0, invokes
42a270 using actor234 scene, feet_radius19e, mode0/iterations3 and remaining
flags per44c3cc..44c418. Copies shared5b19c0 back toactor1d0. On contacts only,
subtracts new rotated offset from resolved point and writes position18 and30;
no contacts leaves positions unchanged although offset already changed.
World lacks owned feet-offset X/Z and full cache association1d0, so don't
substitute body_offset_xz, assume zero or implement a successful stub. Need
owned complete collision offset and shared query integration, then wire Call126.

### Collision offset adjustment44c2d0 arithmetic and response contract

Implemented messiah_pose_offset_change in pose.c. It rotates the old offset
with previous orientation, adds delta with float stores, rotates the new offset
with current orientation, and passes exact collision-space endpoints to an
explicit collision callback. The callback owns real scene/cache processing.
Successful misses commit only offset; hits set BOTH current18 and previous30
positions to response minus new rotated offset. This deliberately differs from
ordinary pose_collision_finish, whose previous-position float roundtrip is not
appropriate here. Matrix translations are ignored. Native invalid inputs or
callback errors preserve offset and both positions; callback-owned side effects
are not rolled back. Disjoint output arrays required.

check_offset_change.py:8192 comparisons against complete original44c2d0,
including original467020 transforms, replacing only42a270 with scripted hit/
miss outcomes. Exact query endpoints, resulting offset and both position slots
PASS; a third of cases uses Call126-style delta(0,0,-offsetZ). This oracle does
NOT prove scene collision/cache or Call126 dispatch. Native tests cover hit,
miss, ignored matrix translation, callback error and invalid-input rollback.
Seven host ASan/UBSan tests and PS4 static library build PASS. Local evidence:
artifacts/offset-change-oracle.json, offset-change-build.log,
offset-change-ps4-build.log.

Original reentry remains blocked at Call126 on iteration2; not rerun because
no probe/dispatch behavior changed. Next integrate complete owned offset1ac/
1b0/1b4 and actor1d0/shared5b19c0 cache lifecycle with collision callback, then
wire4561e0/450120. Constructor evidence already in this file:442a73..442a7f
sets Y from header signedword38;4452c1..4452ca zeros X/Z. Core.feet_offset is
currentY; body_offset_xz is a DIFFERENT field and must not be reused. Existing
world_move is static-world without cache/dynamic preprocessing; do not label
that complete original44c2d0. No PS4 executable/package/gameplay yet.

### Call126 dispatch, owned feet X/Z and120 persistent script runs

World actors now own feet_offset_xz (original1ac/1b4), zero from constructor;
Y remains actor.core.feet_offset. messiah_world_actor_reset_offset implements
450120's abs(Z)>double0.0001 gate (unordered NaN skips like original). Small
values preserve every bit and require no collision service. Larger values
require explicit MessiahOffsetCollision and use verified pose_offset_change;
missing service returns-4 with no actor mutation. Successful service commits
offset and contact-dependent position18/30. No cache or scene inferred.
Call126 dispatch ignores operands/flags and invokes reset_offset callback.
World script default uses owned state and no collision service; external
reset_offset can supply full service using the world API. Thus nonzero-offset
world scripting remains unsupported without an explicit provider.

Oracle check_offset_reset.py:4096 full4561e0/450120 executions,2229 calls of
intercepted44c2d0, exact gate/arguments including neighboring threshold floats,
NaN/infinity PASS. Actual native nonfinite adjusting input still rejected by
pose helper. Native VM tests cover ignored operands, no-service skip, nonzero
failure unchanged, explicit miss service and next-float-above-threshold guard.
Seven sanitizer tests, PS4 static archive and31 CallSub regression cases PASS.
artifacts/offset-reset-oracle.json and callsub-reset-offset-oracle.json.

Actual City1 Bob --script-probe0 1 0 0 120 now completes all120 script/pose
invocations: first80ops192conditions, subsequent81ops192conditions; retained
locals/globals/AI/trigger/camera, action586 animation phase advances and wraps.
Verified120 status0 reports in artifacts/world-original-reset-offset.log.
This is NOT120 game frames: counters frozen, no inter-iteration physics/history,
input, population, scene activation, linked actors or object-animation playback.
Bob's actual owned offsetZ remains zero and therefore does not test collision.

Cache research:5b19c0 is a spatial query cache pointer, not the contact's object
association.42a50f..42a5d9 checks cache sphere center/radius against query sphere,
uses/rebuilds/releases it (427950); don't substitute CollisionAssociation.object.
Static world_move currently excludes this preprocessing. Full nonzero-offset
integration still needs that lifecycle or a separately justified equivalent
query path, not an assumed zero cache. Next advance the repeat harness toward
explicit actor counters and motion stages in original order; retain these
limits and stop on unsupported branch. No executable/PKG or hardware proof.

### Script + static physics + counter composition diagnostic

Added world_probe --script-motion-probe requiring all five trailing values:
counter, ai-seed, script-flags, level-index, repetitions(1..10000). Existing
--script-probe reentry behavior remains unchanged. New mode uses the same
explicit prepared/post-warmup snapshot (prior120 pose and120 motion stages),
not authentic new-game activation. Per iteration: original script, existing
explicit AI work, original461879 postscript flags(core8|08000000,header180&~8),
pose, ground motion, movement collision, contact publication, history, actor
counters, and one shared counter advance. Uses owned feetX/Z plus corefeetY.
Ground/move budgets and workspaces are bounded, selected static scene only.
Any failed stage prevents subsequent stages/counters and stops the loop;
earlier completed stage mutations are retained, not transactionally rolled back.
Actor counter position verified462f60..462f7e after461800. Shared counter stage
is verified463724 but global-script/input/scheduler integration remains absent.

Important exclusions: full eligibility/population,44b250 pre-pose service,
nonzero pending rotation between clock/binding andorientation (pose rejects),
cache/dynamic objects/linked actor interactions, scene activation/object playback.
This is an integration diagnostic, not a complete game tick or gameplay proof.

Actual Bob0 1 0 0 120: first script80ops192conditions, poseaction586 succeeds;
physics commits position(-570.592773,56.0098648,6325.05762), actor active_time1
and worldcounter1. Second script fails after6ops22conditions: rootprogram83,
command32 operation39, type1 atCMP4852547. No second motion/counter stage.
Old --script-probe still passes120 repeats. Seven host sanitizer tests PASS;
new CLI missing explicit snapshots rejects before resources. Logs:
artifacts/world-original-motion-validated.log, world-original-reentry-validated.log,
script-motion-validation.json. Only host probe changed; no new PS4 build proof.

Next type1 research (unimplemented): operation dispatch80aedc[type] points to
4512c0. Calls44d8d0(actor220,raw op24key) then SIGNED deadline>=active_time
skips and clears core8bit04000000 at451440. Due branch chooses model4cmatrix
and pending rotation60/64/68; type10 or exacttype0b selects actor138matrix,
missing matrix branches45ea82. Type20 unless header0d==22 overwrites selected
matrix3x3 identity and angle vector0.44fcd0 receives actor,op,matrix,angles,
three zero extra arguments; nonzero result ORs core04000000. Regardless of
zero/nonzero result it writes timer key op24 to active_time+result via44d910.
Existing AI timers already implement same list44d8d0/44d910 but do not conflate
its gate semantics or infer missing effect service success. Actual op has raw
signedword2=1442,key24=5430,all floats0.44fcd0 first resolvesfloat4/12/16 with
selectors2/4/8, adds extraXYZ; word10 nonzero skips matrix transformation,
otherwise player has special branch44fe7b and nonplayer uses467080. Then
signedword2 resolves selector1. Continue through remaining44fcd0 before wiring.

### Type1 constructor-request decoding44fcd0

Added messiah_script_spawn_request: resolves float4/12/16 through selectors
2/4/8, explicitly rounds resolved values tofloat, adds caller extraXYZ with
float stores, and chooses original coordinate branch. Raw word10 nonzero
uses world coordinates; otherwise player uses world coordinates if7fddb8
nonzero or signed4f89d0>=0. Other cases transform via467080 matrix including
translation. Signedword2 actorID resolves selector1 with original integer
conversion. Raw word8!=0 becomes constructor attach byte. Output atomic on
native errors; unused matrix may beNULL on world-coordinate branches.
Matrix/angles themselves remain host-owned constructor inputs; no actor is
created and no timer is modified by this decoder.

check_spawn_request.py:8192 complete44fcd0 comparisons, actual44d990/467080,
only final4450e0 constructor intercepted.5428world-coordinate cases, local/
global/parameter operands, signed IDs, attach and player gates exact PASS.
Native tests cover translation, explicit world branch, player override/view,
missing matrix/variable and nonfinite input errors. Seven ASan/UBSan tests,
PS4 static archive PASS. artifacts/spawn-request-oracle.json and build logs.

Actual requested1442 resolves through current CMP to program80/header191,
header offset616796,payload28,raw header8=129/header13=0,descriptorfield8=0,
initialaction294, model PC\ACTORS\HALO\DCR\HALO.DCR. Therefore the missing
operation requires another actor/model, not a generic successful timed no-op.
Original44fe2a..44fe6e forwards decodedID,position,pendingangles,matrix,current
actor,current scene,raw word8 boolean,and finalbyte1 to4450e0. Timer receives
constructor return value added modulo32 toactive_time, not necessarily an ID.
Constructor4450e0 is large and has parent/attachment/collision/resource paths.
Continue with HALO resources and native constructor completeness, then wire
type1 gate+resource-backed spawning and resume script-motion diagnostic.
Original diagnostic remains at iteration2,type1CMP4852547; not rerun because
no VM/probe behavior changed. No PS4 executable/package/hardware gameplay yet.

### HALO shared material dependency and owned resource loading

ActualHALO1442/header191 uses signed header+34=235, not an independent absent
texture. Header235 atCMP595867 has parent-2 and path
PC\ACTORS\WEAPONS\MACHGUN\MACHGUN.DCR. Both MACHGUN DCR/cache exist locally.
44236d..4423d8 resolves that header and configures option80, one texture, origin0,
256x256 source dimensions.468960..4689ff copies source model first material's
24-byte descriptor and sets actual width/height/texture0.468870 skips replacing
material flags in shared mode. This explains why HALO has no own .000 cache.

Added shared_material_header to MessiahActorModelSpec (signed rawheader34),
and messiah_model_create_shared. It requires exactly one childpart and a loaded
source texture, copies source cache bytes and first texture descriptor, inherits
depth/material flags, applies the original shared part rectangle and child UV/
geometry preparation, setsoption80. Independent cache API still rejectsoption80.
Owned copy avoids original borrowed GPU/pixel pointer lifetimes: destroying the
source cannot invalidate the child. No automatic CMP resource resolver yet.

model_probe --shared CHILD.dcr SOURCE.dcr SOURCE.000max loads source, creates
child, destroys source, poisons/frees input blobs, hashes child and creates its
private model instance. ActualHALO+MACHGUN passes ASan: parts1,nodes0,groups1,
records156,vertices0,textures1,checksumc1442b924c76ca2a. The zero node/expanded
vertex counts must be handled by actual HALO actor/render path, not called a
rendered model. Log artifacts/halo-shared-model.log. Native tests verify shared
metadata, distinct cache storage, inherited flags, failed-output preservation;
all7 sanitizer tests and PS4 static archive PASS. This change is supported by
original disassembly plus native integration, not a new full original-loader
oracle. No renderer/actor tick or texture appearance claim.

Next implement resource dependency resolution using exposed header ID and use
HALO's real model in type1 constructor/timer path. Currentworldprobe accepts
only one explicitly supplied model, so original script-motion still stops at
iteration2,type1CMP4852547. Need constructor return semantics, insertion,
orientation/parent state and HALO update/removal before declaring operation
implemented. No PS4 executable/package/gameplay yet.

### Type1 timer/constructor return semantics

Original44590b returns SIGNED actor byte213 (copied from header30), not a handle
or Boolean success. RealHALO header191 byte30=0, so successful creation returns0.
Added messiah_actor_timed_create using shared actor220 timer table primitives:
signed deadline>=signed active_time skips constructor and clears core04000000;
due calls explicit creation service. Callback status is separate from original
constructor result. On successful callback, deadline=active_time+signedresult
modulo32; nonzero sets core04000000, zero preserves existing bit. Missing
service returns-4, timer capacity checked before any external side effects.
Errors preserve timer/core flags; callback owns its effects and must not mutate
those timer/flag inputs. No effect is faked when a service is unavailable.

check_timed_actor_create.py:8192 original4512c0..45ea56 executions on normal
model branch, actual44d8d0/44d910; allocator and44fcd0 constructor intercepted.
3999constructorcalls,1111zero-return creations. Native timer list order, flags,
signed comparisons, equal deadlines and wrapping additions match exactly.
Native tests cover callback failure, absent service, full-capacity preflight,
zero-return flag preservation and signed equality. All7 sanitizer tests and
PS4 static archive PASS. artifacts/timed-actor-create-oracle.json and buildlogs.
No original script/probe wiring changed: still stops type1 iteration2.

More constructor evidence for next integration:
-44531c copies supplied angles into pending60/64/68, not immediately matrix.
-44540b..445529 copies provided matrix into orientation78 AND alternate108;
 HALO headerclass104=0 takes this path. No supplied matrix fallback445b15 needs
 explicit support; do not blindly inherit standalone identity assumption.
-445530 sets animation_source268: type8 child inherits parent's268, other types
 store parent directly. HALOtype81 therefore stores Bobhandle.
-445556 initializes core/header;4455db..44564c copies supplied position into
 all five slots, with extra Y adjustment only for type8 (HALOdoesnot).
-44564f creates modelinstance; action294 binding at4456b9..44570d is separate.
-445837..4458be propagates parent header180bit2 to type30 child and existing
 parent230chain;4458c4..44590b inserts into AI or ordinary linked list before
 returning signed213. Existing standalone native spawn is NOT this constructor.

Next connect loaded HALO resource with these constructor stages and actual
ordinary-list lifecycle, then expose the creation service to VM type1 and use
this verified timer wrapper. Keep zero-node HALO rendering/update ownership
and deletion explicit; do not claim operation success from only registering
an inert actor. No PS4 executable/package or physical gameplay yet.

### HALO script prerequisites: vector copy/add and empty animation groups

Inspected actual program80:18 commands19 operations. Starts three type18/sub32
vector copies (CMP4679787/4679851/4679915), then sub15 actor position, Calls30,
scalar changes, Call23, vector33/vector10, type29, type3 deletion and type30light.
Do not register an inert HALO actor and call type1 complete: it has real scripts
and deletion/light behavior that the scheduler must execute.

Extended messiah_vector_operation with sub32 (45a650) and sub10 (45a180):
destination rawword8 selector1, second vector rawword2 selector2, using existing
owned local/global/active-parameter resolution. Copies preserve all raw bits;
addition uses ordered extended float arithmetic. Components are read/written
sequentially to match original overlapping payload behavior, not memmove-style
whole-vector snapshots. Resolve both descriptors before writes on native errors.

Expanded check_vector.py to8192 full45a100+44db10 comparisons,5461parameter
cases, sub10/15/25/26/27/32, raw bit patterns for copies and finite arithmetic;
identical/overlapping vector allocations and full tables compare exactly PASS.
Native overlap tests explicitly verify copy[1,2,3,4]->[1,1,1,1] and add->
[1,3,6,10], invalid second descriptor leaves storage unchanged. Seven host
sanitizer tests and PS4 static archive PASS. artifacts/vector-copy-add-oracle.json.

Isolated halo script baseline originally failed operation0 sub32; now completes
three operations and stops command4 operation3 sub15CMP4679979 because this
probe has no world position. Log artifacts/halo-script-vector32.log. Attempting
its current animation+spawn-set CLI discovers another real prerequisite:
HALO initialaction294 has animation_parts=0,groups=0; probe rejects empty
animation snapshot before it reaches position initialization. Evidence
artifacts/halo-script-position.log. HALO model also has0skeletonnodes. Do not
invent an animation or remove action294 just to pass the probe: original
null-group constructor/clock/binding and parent animation_source268 behavior
need explicit representation before live HALO spawn/update integration.

Next inspect action294 empty-group path alongside constructor parent/matrix
and lifecycle before wiring type1. Bob script-motion still fails at iteration2
because actor creation service remains absent. No PS4 executable/package or
hardware gameplay; host vector verification is not HALO visual proof.

### Empty initial action resource binding

World actor preparation now accepts zero animation groups and stores a real
owned action record with a NULL playback group and SIZE_MAX selected group.
Evidence: constructor4456b9..44570d stores initial action and selector result;
440910 tests action+24, jumps4409f9 and returns0 before RNG or ordinal writes
when its group list is empty. No sequence, pose samples or timing are invented.
Nonempty selection failure remains an error. The resource budget includes the
owned action cache even with zero parts; failures preserve actor and RNG.
Seven host ASan/UBSan tests pass, including empty-action ownership, budget
failure atomicity, unchanged RNG and refusal to run the unsupported rigid-actor
pose update. OpenOrbis static archive builds. No PS4 executable or gameplay.
This is constructor resource preparation only: empty-group clock/rigid update,
parent animation source, live type1 creation and HALO lifecycle remain next.

### Null-group clock and HALO diagnostic

Original full animation updater447db0 tests actor164 at447dcd and returns via
4487d1 before any actor mutation when NULL. `messiah_animation_clock_step`
now accepts a NULL group (also NULL action) as an unchanged clock and zero
effects. This deliberately preserves actor_flags10000 and constraint flags,
not merely phase. Existing pose binding4492d0 already handles NULL resources.
Oracle tools/check_animation_clock.py executes1024 full-function NULL-group
cases without hooks, comparing all0x274 actor bytes plus native clock/effects;
8192 nonempty clock cases remain passing. Local report:
artifacts/animation-clock-null-oracle.json. Seven host sanitizer tests pass;
OpenOrbis archive builds, no executable/PKG or physical test.

script_probe now accepts empty initial action resources too. Actual command:
build/native-host/messiah_script_probe media/extracted/app/Messiah.cmp --actor 1442 2 0 media/extracted/app/pc 1 2 3 media/extracted/app/pc/3dxprj/S1R4.3dx
passes2 invocations,18commands,2conditions,8operations, action294 groups0.
Log artifacts/halo-empty-action-script.log. Position explicitly comes from
S1R4 metadata, NOT a live Bob constructor. Frozen counter/no linked parent
means this exercises only the currently eligible HALO script branch, not its
complete18-command lifecycle or live child behavior.

Next: live child constructor/parent animation_source268 and rigid model update.
Do not simply skip update_pose to claim integration. 461a8f calls binding4492d0,
461aed calls model processing46fc40 (begins46d5f0 eligibility; model flags8
skip), then448a20 motion. World update_pose still rejects NULL group/zero nodes.
Bob script-motion iteration2 still stops at type1 creation service.

### Parented constructor pose/source stages

Added messiah_world_actor_spawn_parented: accepts resolved constructor parent,
matrix and pending angles, runs the existing owned spawn stages and installs
orientation78, alternate108, pending60/64/68 and animation_source268 before
returning its handle. Preflight validates parent/source handles, transforms and
CMP; spawn failures leave registry/output unchanged. No resource activation or
VM type1 integration is implied. Caller must still implement player/view
argument overrides and preallocation collision; no attachments or scheduler
lists are created by this helper.

Original44531c..445556 rules: ordinary supplied matrix copies all12floats to
both matrices; absent matrix inherits parent's orientation, otherwise identity.
Type8 child inherits parent's268; other types use direct parent. Header104bit10
with a parent whose source268 has type20 sets identity matrices and clears the
source link. Pending angles survive that reset. No previous orientation is
invented. Oracle tools/check_parented_spawn.py executes that original segment
without hooks and compares native output bits/handle mapping through a compiled
world-API shim. 1024cases PASS including309 special resets. Report:
artifacts/parented-spawn-oracle.json. Native tests additionally cover invalid
parent/source, nonfinite angles, budget failures and count/output atomicity.
Seven host ASan/UBSan tests PASS; OpenOrbis static archive builds.

Next remains live type1 constructor service: automatic HALO shared model/action
resource resolution, parent collision prerequisites, activation/list semantics,
and rigid actor update/deletion/light behavior. The new API is a constructor
stage, not full4450e0. Bob script-motion still stops at creation iteration2.
No executable/PKG or physical PS4 gameplay verified.

### Native resource dependency plan from actor ID

Added messiah_cmp_find_header (full CMP validation, first matching unsigned
header ID, borrowed prefix+payload span), messiah_header_model_spec (path,
scale/material flags/capacities/shared-header without requiring an actor
record), and messiah_actor_model_chain (child-to-source dependency plan).
The chain validates every dependency/path before writing outputs, reports
required count with -2, and rejects missing/cyclic chains with -1. No files
are opened by the runtime APIs. Actor model spec shares the same decoding.
Tests cover a dependency without an actor descriptor, every truncated length,
cycle, missing dependency, unterminated path and output preservation. Seven
host sanitizer tests PASS; PS4 static archive builds.

Actual --resources probe output:
HALO1442: header191 ->235 -> independent(-2), bothscale0.1, bothmaterialflags0;
paths PC\ACTORS\HALO\DCR\HALO.DCR and PC\ACTORS\WEAPONS\MACHGUN\MACHGUN.DCR.
Bob1439: header157, independent(-1),scale0.1, materialflags0x80,
path PC\ACTORS\BOB\MOD\TEST\BOB.DCR.
Logs artifacts/halo-resource-chain.log and artifacts/bob-resource-chain.log.
Command: build/native-host/messiah_model_probe --resources media/extracted/app/Messiah.cmp 1442

Next connect this dependency plan to platform file lookup/cache format and
model ownership, loading source before child; use actual resource scale/flags
rather than earlier manually chosen probe defaults. --resources is metadata
validation only, not automatic file loading or a renderer. Live type1 creation,
activation, rigid update and full HALO lifecycle remain outstanding. No PS4
executable/PKG or physical gameplay evidence.

### Automatic native actor model chain loading

Added native/include/messiah_model_loader.h and native/src/model_loader.c.
messiah_actor_model_load obtains the validated CMP dependency plan, loads its
independent source DCR/cache first, then each child DCR using create_shared.
Only current source/next child coexist; shared material bytes are copied, all
provider buffers released, and the final model owns its resources. Caller
chooses depth/options explicitly. Budget is per model operation plus plan,
NOT a peak-memory cap including provider file buffers. Failure retains *out
and destroys temporary models. Source material flags and each header's own
scale are used; material_flags80 is distinct from loader options80 reuse.

Host model_probe --actor adds component-wise case-insensitive file lookup,
rejecting ambiguous names and dot/parent components. It uses explicit8-bit
cache mode, options40 and same-directory .000max cache files. This provider
is a host diagnostic; platform-specific/general cache selection remains work.
Verified actual files through:
build/native-host/messiah_model_probe --actor media/extracted/app/Messiah.cmp 1442 media/extracted/app
HALO loads235 DCR(1532bytes), cache(66344bytes), then191 DCR(1964bytes):
parts1,nodes0,groups1,vertices0,textures1,materialflags0.
Same command with1439 loads Bob DCR(302054bytes),cache(464396bytes):
parts7,nodes25,groups265,vertices12419,textures7,materialflags80.
Both use CMP resource scale0.1 rather than the old manual probe scale1.

Native tests exercise all three provider read failure positions, plan budget,
invalid geometry, buffer release counts, inherited material flags, different
source/child scales and data validity after provider buffers are freed.
All7 host ASan/UBSan tests PASS and OpenOrbis static archive builds.
Next integrate loader/resource lifetime with parented world creation, action
binding and actual type1 service; do not prematurely free model borrowed by
an actor. Activation/list ordering, preallocation collision and rigid actor
update/lifecycle remain. No PS4 executable/PKG or physical gameplay proof.

### World-owned automatically loaded actor models

messiah_world_actor_load now joins CMP/provider model loading to known parented
constructor stages. The slot privately owns the loaded model; public actor
snapshots still only borrow the model through their instance. Removal and
registry destruction destroy instance/action state before owned model. Borrowed
model spawns remain borrowed. Failed construction frees the newly loaded model;
full registry fails before provider I/O. Provider callbacks must not mutate
registry/CMP. No action preparation or activation/list semantics are implied.

Actual integration probe:
build/native-host/messiah_model_probe --spawn-pair media/extracted/app/Messiah.cmp media/extracted/app
loaded Bob1439 plus HALO1442 using real dependency chain, registered2 actors,
HALO source handle points to Bob, action294 retained. Removed HALO and verified
Bob's live model still has25nodes, then destroyed registry under sanitizers.
Position0,0,0 and scene token1 are explicit diagnostic inputs, not a new-game
spawn or original type1 dispatch. No animation binding or ticks in this probe.

Native tests cover provider storage already released while actor/model remain
readable, actor-budget failure after model loading, full registry without I/O,
removal/reuse with nonrepeating handles and registry teardown. Initial fixture
used capacity0 (19000-vector default), exceeding100KB actor budget; corrected
fixture to explicit100 rather than weakening production budget checks.
All7 ASan/UBSan tests PASS and OpenOrbis archive builds. Next bind actual initial
actions in loaded creation and supply type1 service only after its collision,
activation/list and rigid child lifecycle prerequisites are represented.
No PS4 executable/PKG or physical gameplay validation.

### Loaded pair action/pose/script integration

Extended --spawn-pair to load actual anim.idx/anim.dta and bind initial actions
using shared RNG seed1,2,3: Bob534 has3groups/25nodes; HALO294 has0groups/0nodes
and consumes no RNG. Four Bob pose stages succeed with CMP-scaled loaded model;
HALO's linked frame query matches Bob at0,1,2,3. Archive buffers outlive world
teardown. No child pose skip is presented as an implemented rigid update.

The integrated HALO script initially failed operation0: world_script only
forwarded vector callbacks externally, despite owning actor position/locals.
Added native default vector dispatch using actual actor variables, globals,
parameters and position. External override remains authoritative; scope/data
mismatch rejects. Regression tests cover global-vector actor-position output,
external override precedence and failure preserving data for invalid position.

Actual --spawn-pair now runs HALO program80 twice against the same world/loaded
actors and owned globals: both status0,4operations,1condition. Then removal of
HALO preserves Bob's model. Log artifacts/loaded-pair-actions.log. Counter0 is
explicitly frozen; no full lifecycle, original script order, physics or live
Bob type1 creation implied. All7 ASan/UBSan tests PASS; OpenOrbis archive builds.
Next connect constructor service only with its activation, parent collision,
attachment/list and rigid child-update prerequisites. Bob script-motion still
has no creation service. No PS4 executable/PKG or physical gameplay evidence.

### HALO state-gated branch / view query63

--spawn-pair now accepts optional COUNTER STATE [VIEW_MODE] snapshots, print
sink and precise missing query/operation diagnostics. This does not infer any
original state transition. Counter1/state0 still executes only4operations and
1condition twice. The next branch is gated by actor state bit10000 (first
condition query7 versus65536), not counter progression alone.
With counter1/state10000 it prints INCOMING and completes6operations before
query63 command10. Added messiah_world_actor_view_query implementing original
44ece4..44ed10/44fc4c/44fc80: follow268 until first type8, its header180bit2
forces0; otherwise signed-negative view4f89d0 gives0, nonnegative gives mode+1
with32-bit wrap. Stale/cyclic links rejected; stop at first type8 even if its
next link is invalid. Unit tests include linked suppression, INT32_MAX wrap,
negative mode, stale link and cycle output preservation. This turn uses static
original disassembly plus native tests, not a new Unicorn oracle for query63.
World does not invent a default global view snapshot: probe explicitly supplies
it through external query callback. This API can back future game-view state.

Command with additional -1 view snapshot reaches next missing query79 at
command11: original44ee7f signextends global byte7fddb8. Do not guess that
camera override in full integration. Logs artifacts/halo-counter-one.log,
artifacts/halo-state-active.log,artifacts/halo-state-view.log. Baseline zero
snapshot still passes in artifacts/halo-state-baseline.log. All7 host sanitizer
tests and PS4 static archive pass. Need establish where real HALO state10000
comes from before treating this diagnostic branch as a scheduled lifecycle.
No script-created HALO, executable/PKG or physical PS4 gameplay proof yet.

### Shared camera override snapshot / query79

Added known/unknown game-state byte camera_override (original7fddb8) with
messiah_game_camera_override_set and world setter. Query79 ignores mask and
sign-extends the full byte; it does not reduce it to a boolean or consume it.
World script routes79 to shared game state, unknown snapshot fails. This is
separate from script flags and signed view mode4f89d0. ctypes Game layouts in
check_game_counter/check_cheat_queries updated (other tools import these).

New tools/check_camera_override.py executes full original44e1f0 query79 without
hooks for256byte values x4masks;1024cases PASS including preservation and no
actor access. artifacts/camera-override-oracle.json. Native test covers unknown
snapshot, all256 patterns and unrelated counter preservation. All7 host
ASan/UBSan tests PASS; OpenOrbis static archive builds.

--spawn-pair optional arguments now COUNTER STATE [VIEW_MODE [CAMERA_OVERRIDE_BYTE]].
Explicit diagnostic1/0x10000/-1/0 gets past query79 and reaches Call23:
CMP4680508,type4,function23,rawmode40,value40. Six operations/four conditions
complete before command11 operation12 fails. No callback/effect was skipped.
Evidence artifacts/halo-camera-override-zero.log. Actual state10000 transition
and camera globals lifecycle remain unimplemented; these are supplied snapshots.
Next inspect original Call23 and continue parent collision/activation/rigid
actor lifecycle prerequisites for live type1 creation. No PS4 executable/PKG
or physical gameplay verification.

### Call23 shared material effect

Original452760..4527b8 sets first part's material+6 to84d2, then resolves signed
opword8 via44d990 selector1 and stores float into instance88. Trailing float12
is ignored. Implemented messiah_model_effect23 and model-instance/world-script
service, with a new appended ScriptCalls.material_effect callback. External
service can override default. Unknown/invalid operand preserves old instance
value but leaves material flag write committed, matching original order.

Material flags are now a refcounted mutable per-texture state separate from
immutable geometry/cache and initial ModelView.material_flags snapshot. Shared
children alias source texture0 even after source resource destruction. APIs
messiah_model_material_get/set expose live flags. Current host viewer still
uses initial flags for its static upload; dynamic GPU/state updates and full
original header resource-cache identity across separate loads remain work.
Each actor_model_load still creates a private chain, not a global header cache.

Oracle tools/check_material_effect.py:4096 full original handler+real44d990
cases without hooks, bit-exact flags/float for literal/local/global/parameter
operands, signed words and ignored fields. artifacts/material-effect-oracle.json.
Native tests verify sibling/source flag propagation, invalid texture index,
source-destroyed child material access via loader, instance value and partial
flag write on operand failure. Seven ASan/UBSan tests and PS4 static archive
pass. Updated CallSub ctypes callback layout;31CallSub oracle cases pass.

Actual --spawn-pair ...1 0x10000 -1 0 now completes7operations and4conditions,
past Call23. Next missing query6 with mask50, command12. Original query6 at
44e286 calls4408d0, scales result by100 then signed divide256. Follow random
state/source before implementing; do not replace with unrelated host RNG.
Log artifacts/halo-call23.log. State/camera snapshots still explicit, not an
implemented activation transition. No live type1 creation or PS4 gameplay.

### Query6 script random generator

Implemented shared script RNG snapshot in MessiahGameState, physical word
order4f70f4/f8/fc, and world setters/query. Original4408d0 updates three words
with XOR/add/subtract modulo32; query6 uses the low byte of signed result>>16,
multiplies100 and divides256. Result0..99. This generator is independent of
animation439d30 (4f70dc/e0/e4) and CRT AI RNG. Query6 ignores mask and consumes
one draw; unknown snapshot/invalid output does not advance. World script now
routes6 to the shared generator. Game ctypes layouts updated.

New tools/check_script_random.py executes full44e1f0 query6 +4408d0 without
hooks:2048seeds x4consecutive draws, all3 next words and result exact;8192PASS,
all100 outputs observed, sentinel animation RNG preserved. Report
artifacts/script-random-oracle.json. All7 host ASan/UBSan tests and OpenOrbis
static archive pass. Query6 now consumes RNG even in short-circuit conditions
when original traversal actually evaluates it.

--spawn-pair optional args append RNG0 RNG1 RNG2 after camera override byte.
Diagnostic command:
build/native-host/messiah_model_probe --spawn-pair media/extracted/app/Messiah.cmp media/extracted/app 1 0x10000 -1 0 4148550645 2265708939 1169538886
These3 values are original PE initial data, supplied explicitly; no claim that
they are live/new-game state after other RNG consumers. HALO reaches command14,
operation13, CMP4680636 type17 flags1 sub31, with7completed operations and
7conditions. Log artifacts/halo-script-random.log. Next reverse scalar op31,
then vector33/type29/deletion/light paths as encountered. Original state10000
activation, live type1 constructor and rigid update remain unimplemented.
No executable/PKG or physical PS4 gameplay proof.

### Scalar31 random amplitude using shared4408d0 state

Implemented messiah_script_random_next raw signed-high16 output, reused by
query6 and new messiah_scalar_random_operation. Full original459580 dispatch
selects destination via44db10,459820 resolves float op4 selector2, rounds it to
float in destination, draws4408d0, subtracts32768 from signed result, multiplies
by exactfloat1/65536 at80b140, multiplies rounded source and stores float.
This signed behavior is retained rather than substituting symmetric host RNG.

World adapter uses the same known game.script_random words as query6. Added
ScriptCalls.scalar_random callback before material_effect and updated CallSub
ctypes layout. Generic scalar_operation still rejects RNG operations without
an explicit random service. Invalid destination/source fails before consuming
RNG or changing output; actual valid values preserve original bit results.

New tools/check_scalar_random.py:4096 complete459580 dispatch cases with actual
44db10,44d990,4408d0, no hooks; entire local/global tables and all3RNG words
match, including parameter remapping and integer-source float rounding.
artifacts/scalar-random-oracle.json. Rechecked query6 oracle8192 and CallSub31,
allPASS. Native tests include known amplitude4096 result-2048 from seed1,2,3
and invalid destination/source preserving RNG/output. All7 ASan/UBSan tests
and OpenOrbis static archive pass.

Same explicit HALO probe state/camera/seed snapshot now completes8operations,
7conditions and stops at command14 operation14 CMP4680668 type18 sub33.
Evidence artifacts/halo-scalar31.log. Next implement vector33 (angle fromlocal6,
length20 tovector5), then actual downstream type29/deletion/light behavior.
State10000 activation, live type1 creation and rigid updates remain missing.
No PS4 executable/PKG or physical gameplay verification.

### Vector33 angle and magnitude

Implemented original45a6a0 vector sub33 in the existing world vector service.
Destination word8 selector1 uses normal vector resolution. Signedword2 angle
selector2 is multiplied by the exact original double80b120
(0x1.921fb54442eeap-10), rounded to double, then float4 magnitude selector4
is resolved. Original x87 fsin/fcos produce X=-sin(angle)*length, Z=cos(angle)*
length; Y is positive zero. x86/x64 use the same instructions; other hosts use
long-double libm (not covered by the bit-exact oracle). Inputs are resolved
before any destination write, including overlapping scalar/vector storage.

New tools/check_vector_angle.py executes original45a100 dispatch and real
operand resolvers without hooks:4096 immediate/local/global combinations,
whole local/global buffers match exactly. artifacts/vector-angle-oracle.json.
Existing copy/add/position oracle8192 cases still passes. Native regression
checks zero/quarter-turn signs and invalid source preserving the destination.
All7 host ASan/UBSan tests and OpenOrbis static archive build pass.

Explicit HALO diagnostic (same state10000/camera/RNG snapshot as above) now
completes10operations,7conditions and stops command14 operation16 at
CMP4680732 type29 flags33 word2=26 arg4=41 word8=0 word10=5.
Log artifacts/halo-vector33.log; exit1 is the expected unsupported operation,
not a successful whole script. Next decode/type29 service integration, then
actual downstream deletion/light behavior. Actual activation transition,
live type1 constructor and rigid update remain missing. No playable PS4
executable/PKG or physical-console verification.

### Type29 particle request operands

Added messiah_script_particle_decode in vector.c/h: template dword4, first
vector word10 selector1, second vector word2 selector2, signed transform
word8, byte16 mode, override from SIGNED INTEGER dword12 converted to float
before scalar selector4 resolution and original masked-shift integer conversion.
This API only decodes raw operands; it does not bypass constructor eligibility,
transform selection or create a particle. Not wired as a successful VM service.

Original45b9b0 resolves both vector descriptors, checks types2/5, then:
- transform>0 requires actor10 model and model5c bone matrices; matrix index*48.
- transform0 requires actor10 model, uses model4c root matrix.
- negatives branch460120: -3 camera-linked transform, -2 special basis path,
  other negatives use global5cdfd8 scene index. These transforms remain missing.
Nonnegative branches call43af10(template,vector1,vector2,matrix,actor,override,
transform,word0,mode). Missing model/bone storage skips before override resolution.

New tools/check_particle_request.py executes45b9b0 through43af10 entry with
real vector/scalar resolvers, no hooks,4096 exact comparisons. Checks arbitrary
vector bit patterns, local/global references, signed integer-to-float rounding,
root/bone matrix pointer selection and output atomicity on invalid references.
Does not execute particle constructor or negative transform branches; no CallSub
parameter cases yet. Report artifacts/particle-request-oracle.json. Native
regressions cover template/vector mapping, override-1, fractional truncation,
invalid-source output preservation. All7 ASan/UBSan tests and PS4 archive pass.

Actual HALO op4680732: template41, localvector5, globalvector26, transform0,
override-1, mode0. CMP has90 particle templates, each516bytes immediately after
header[0]*264 records at44; template41 begins537056. Original43af10 uses runtime
templates5c1e30 with same0x204 stride; creates and links instances through5c1e2c,
with scene visibility checks, template resource caches and further services.
Original43bf30 mode0 gate tests signed template15c>2, otherwise globalfloat4f7124
against float809978 and may increment skipped counter5c1e20. Do not replace
actual allocation/update/render work with an unconditional success/skip.
Next implement particle template loading and43af10 lifecycle, starting from
HALO41 then shared transforms/update/drawing. HALO probe remains stopped at
operation16 type29; no new full-script success or PS4 executable/PKG proof.

### Particle template table and HALO image dependency

Added messiah_cmp_particles, full-CMP validated borrowed section1 span/count.
Original4b2e9d..4b2ef1 reads section0 count*264 then particles count*516 into
5c1e30, sets count5cdfb0. No reordering/relocation at this stage. Native API
preserves output on invalid/truncated CMP. Serialized pointer slots remain
opaque: immutable templates are not live particle state.

New tools/check_cmp_particles.py executes that original loader slice with only
the file-read service hooked. All90 supplied records (46440bytes at515900)
match the native span exactly. Tests include whole-file truncation, including
a truncated later section, preserving outputs. artifacts/cmp-particles-oracle.json.
All7 host ASan/UBSan tests and OpenOrbis static archive build pass.

Constructor dependency traced statically: HALO template41 has wordd0=26,
bytece=0, signedword15c=16. Original43be62 calls440610 to find header26,
rejects flags&0x30, obtains header11c image cache or calls42b1b0 on its path.
Native find_header resolves26 at645764,565bytes,flags0x42, path
PC\FX\OTHER\TWINK6.PIK. Supplied file pc/fx/other/Twink6.PIK is874bytes.
Original42b1b0 loads the entire image through424c30. Header dwords are
frame_count8,width16,height16,payload_offset32; signed16 frame offsets at16.
42b542 reads selected frame offset, adds file+header12, then42b595..42b633
expands rows. Signed positive control copies that many literal bytes; negative
and zero controls branch42b825/42b860 and still need full semantic validation.
These are static findings, not a verified PIK decoder or texture renderer.
Next implement bounded PIK decoding and compare original row expansion, then
feed the image resource into the particle constructor/lifecycle. Do not treat
missing image support as a reason to skip particles. HALO remains at type29;
no executable/PKG or physical PS4 gameplay proof.

### Native PIK frame decompression

Added messiah_pik_frame (pik.c/h), built for host/OpenOrbis. Header is four
u32 values: frame count,width,height,data base; signed16 offsets at16 select
frames relative to data base. Output is compact width*height byte samples,
not RGBA. Positive controls copy literal bytes, negative controls repeat the
following byte abs(control) times, including-128. Zero does NOT advance the
source: original leaves remaining output and later rows untouched. Caller
initializes destination; decoder preserves that behavior. Original remaining
row count is tested for!=0, so runs crossing a row are allowed if bounded by
the total image buffer. No silent truncation or invented padding.

Selected stream is preflighted before writes, then decoded; bad dimensions,
frame/table/stream bounds, insufficient output capacity preserve pixels/info.
Other frames not decoded; input/output/info disjoint. Original atlas packing,
palette expansion, resource cache and GPU upload remain separate.

New tools/check_pik.py runs original42b595..42b633 row decompressor without
replacing services (read-only memory hook observes overreads). Every accepted
frame across41 supplied PIK files matches exactly:218 real frames plus3
synthetic repeat-128,cross-row,zero cases,221cases/260372bytes total. Report
artifacts/pik-oracle.json. Twink6.PIK all8frames included. The42nd file,
pc/fx/riotshield/hurly.pik, is rejected: its first row crosses the declared
width, expands62190bytes then reaches EOF20101 without row completion/zero.
Original reads byte20101 beyond the file; emulator zero padding previously
masked this. Native preserves output and rejects; handling this legacy asset
for actual runtime remains unresolved, not silently classified as supported.

New native_pik regression tests truncation at every byte, output atomicity,
repeat/literal/zero/cross-row semantics, capacity/dimension/index/offset bounds.
All8 host ASan/UBSan tests pass; PS4 static archive builds. Original42b6d6 loads
pc\fx\palette\Explo.pal (present as Explo.PAL), so byte samples are palette
indices. Palette conversion/blending still needs verification, then particle
image resources/43af10 lifecycle integration. No PS4 executable/PKG proof.

### PIK RGB palette conversion

Added messiah_pik_palette_rgb: exactly256 little-endian16-bit palette entries,
indexed byte input to RGB24. Original425f60 ->426680 ->426723 uses RGB555:
R=(word&7c00)>>7,G=(word&3e0)>>2,B=(word&1f)<<3. Bit15 ignored; maximum248,
not replicated255. This is original RGB24 conversion, not inferred RGBA alpha,
color-key or blending. Disjoint buffers, capacity/overflow checks before writes.

New tools/check_pik_palette.py executes full425f60 without hooks, all65536
possible words and all256 actual Explo.PAL entries:65792 exact colors. Report
artifacts/pik-palette-oracle.json. All8 ASan/UBSan tests and PS4 static archive
pass; full PIK frame corpus comparison rerun passes with existing hurly rejection.
Native tests include upper bit, black/white/magenta and atomic bad-capacity cases.

Actual Twink6 decode + this native palette converter produced local RGB contact
sheet artifacts/twink6-native-rgb.png,128x16,8frames, SHA256
b3e0a576450779fcfc70c8a41e5bdc633d0a648e0bfeffdebcdfd6234c4b5aa3.
Visual inspection shows the eight orange starburst frames. Pixel buffers were
explicitly zero-initialized. This is PC RGB decoding, not alpha/additive blend,
GPU upload or particles in-world. Original atlas layout42b1b0 and cache resource
representation, then43af10 constructor/update remain next. No PS4 executable/PKG.

### Owned PIK resources and real HALO resource chain

Added opaque MessiahPikImage with create/retain/release/frame view. Owns all
RGB frames independently of source/palette buffers; immutable shared storage,
single-threaded reference count with overflow guard. Budget checks cover peak
object+allRGB+one temporary index buffer. Invalid later frame frees partial
work and preserves *out. No implicit global cache or GPU atlas. Unwritten PIK
pixels explicitly start at palette index0; not a claim about original allocator
contents. Separate frames retain complete source data without guessing atlas
packing. Constructor needs its own lifecycle integration.

New native lifetime tests free/mutate original data, retain/release and verify
both frames, invalid later frame preserving live object, bad frame unchanged
view, budget. tools/check_pik_image.py integrates verified codecs across41
images/218frames, verifies retained owned pixels after source destruction;
hurly.pik remains rejected. artifacts/pik-image-check.json. This is an ownership
integration check, not another independent original-code oracle.
All8 host ASan/UBSan tests and PS4 static archive build pass.

Added host model_probe --particle CMP TEMPLATE_INDEX INSTALL_ROOT. Resolves
actual template wordd0 -> header -> bounded image path -> case-insensitive local
file and shared Explo.PAL; creates owned image then frees input buffers before
viewing every frame. Actual command:
build/native-host/messiah_model_probe --particle media/extracted/app/Messiah.cmp 41 media/extracted/app
Result:template41/header26/Twink6.PIK,8frames16x16,6144RGBbytes.
Log artifacts/halo-particle-image.log. This is a resource diagnostic, not VM
success or original resource eligibility/atlas behavior. Next integrate image
cache with43af10 particle creation/update and actual scene/model transforms.
HALO script still stops type29. No executable/PKG or physical PS4 proof.

### Full original HALO particle constructor execution

Added tools/trace_particle_constructor.py. Runs complete original43af10 with
actual CMP template41 and header26, explicit cached8x16x16 PIK metadata,
identity actor/root matrix and vectors(1,2,3)/(0,1,0). Allocator is substituted
(poison-filled516-byte block);43ef60 visibility returns explicit0/1. Everything
else, including440610 header lookup,467080/467020 transforms,439db0 spread
helper and439d30 animation RNG, executes original instructions. This does NOT
implement native particles or establish actual in-game visibility.

First run exposed actor10->model4c dependency in preallocation visibility path
43bd38..43bd53; fixture now provides an explicit model/root matrix. Completed
visible run:607instructions,one516-byte allocation, one visibility call,
440610 once,467080 twice,467020 once,439db0 once,439d30 once. Seed1,2,3 becomes
2,7,3. Instance position54 and baseline4/60 are(1,2,3),direction78=(0,1,0).
This RNG is shared with animations, distinct from4408d0 script RNG. The complete
instance is copied from the template after resource cache modifications and
linked through global5c1e2c before numeric initialization; preserve ordering.

--audit runs16seed snapshots for both visibility results:32PASS,16created,
16rejected. Rejected branch allocates nothing and preserves RNG. Positive path
always consumes exactly one439d30 in this actual template, phase written at ec.
Reports artifacts/particle-constructor-trace.json (single run),
artifacts/particle-constructor-cases.json and particle-constructor-audit.json.
Trace CLI supports --rng R0 R1 R2 and --visible0/1 (space before the value).
No new native source in this step, so no repeated host/archive rebuild needed.

Next reproduce actual43af10 instance initialization against this full-function
oracle. Helpers:439db0 spread initialization called43b31a; actual HALO template
has zero spread amplitudes, so no draw there. Optional angular initialization
43b366..43b8e7 only if any word164/16e/178; follow actual template without
hardcoding template ordinal. Phase generation43b9ef calls439d30 and multiplies
double8099d8, then branch flags149/148 determine further random initialization.
Constructor resource cache is shared and can change even on later rejection.
Image ownership exists but native instance registry/update/render and VM type29
integration remain outstanding. HALO still stops at type29; no PS4 PKG/gameplay.

### Native particle initialization final stage

Added native/src/particle.c and messiah_particle.h, built for host/OpenOrbis.
messiah_particle_init_tail reproduces43b9e8..43baa3 on a516-byte record without
dereferencing legacy pointer slots. Uses existing shared
messiah_animation_random_next (439d30) for phase ec, exact double8099d8
0x1.47b0a3dc29000p-21; clears f0/151/cf/bb/c4, sets c0=1, masks108/10c/110 to
12bits, derives18f from114/118/11c. If148!=0 and149==0, consumes second draw,
sets c4 to draw*float8099e4*(image_frames-1) with original extended precision.
Explicit resolved image count validated only on that branch; errors preserve
record+RNG. This is a constructor stage, not a complete particle or VM service.

New tools/check_particle_init_tail.py executes original stage + real439d30,
no hooks.4096 whole-record and RNG exact matches,878random-frame cases,
including frame counts1/8/256/65536/INT32_MAX and arbitrary untouched bytes.
Report artifacts/particle-init-tail-oracle.json. Native tests validate known
shared state, bit masks, flags and invalid-frame-count/record-size atomicity.

trace_particle_constructor.py now accepts --library for optional native final
stage comparison: captures actual input at43b9e8 during full original43af10,
then compares native result to full original returned record and RNG.32cases
pass (16created with native tail comparison,16visibility rejects unchanged).
Report artifacts/particle-constructor-native-tail.json. This does not compare
native earlier stages; allocator/visibility substitutes remain explicit.
All8 host ASan/UBSan tests and PS4 static archive pass.

Next implement earlier numeric initialization (spread439db0, angular fields,
scale/lifetime43b8ed..43b9e8), then native allocation/resource/list lifecycle
and VM type29 integration. HALO still stops type29. No executable/PKG or
physical PS4 gameplay proof.

### Native particle size initialization

Added messiah_particle_init_size, original43b8ed..43b9e8. Nonzero1dd consumes
two shared animation RNG draws, setting140/144 from sources1d4/1d8 using exact
double0x1.5558000555600p-16 and float0x1.555556p-2, preserving x87 order.
Mode byte d7=1 sets d8/dc to size/signedword15c. Mode2 replaces140/144 with
unsigned bytesf8/f9 and sets negative(old-size minus byte)/signedword15c.
Other modes preserve derivative fields. Zero lifetime preserves original IEEE
behavior (no invented clamp). Nonzeroce offsets position54 by size140*direction78,
copies old position into1b0/1bc and new position into60. Record pointer slots
remain opaque. This stage does not allocate, publish or run final init_tail.

New tools/check_particle_init_size.py:4096 exact full516-byte+RNG comparisons
against original43b8ed..43b9e8 and real439d30;2658random-size cases, modes0..3,
positive/negative/zero lifetime and offset branch. No hooks. Report
artifacts/particle-init-size-oracle.json. Native regression checks known sizes,
derivatives/position, RNG consumption and invalid-size atomicity.

Full constructor trace --library now captures at43b8ed, runs native size then
native tail and compares to original returned instance+RNG. All32cases pass,
16created with native stage comparison and16visibility-rejected. Report
artifacts/particle-constructor-native-size-tail.json. Earlier original stages
still supply native-stage inputs; this is not a full native constructor test.
All8 host ASan/UBSan tests and PS4 archive pass.

Next implement spread439db0 and angular fields43b366..43b8ed, then combine
native transforms/resource lookup/allocation/list lifecycle and VM dispatch.
HALO remains at type29. No PS4 executable/PKG or physical gameplay proof.

### Native particle initial spread

Added messiah_particle_init_spread reproducing full439db0. Six amplitude
floats84..98 and mode bytesb4..b9 control position54 and direction78 deltas.
Zero and unordered(NaN) amplitudes skip RNG, as originalfcomp/je; each active
component consumes one shared439d30 in order. Position modes0/1 add/subtract a
scaled random magnitude; other modes use centered distribution. Direction
modes0/1 include the original one-third baseline; other modes use a signed
gap around zero with an intermediatefloat rounding before adding that gap.
Exact original float/double constants retained. All six deltas round to float
before adding to existing positions/directions. No normalization/clamping.

New tools/check_particle_init_spread.py executes complete439db0 +439d30,
no hooks:4096exact whole516-byte+RNG comparisons,6133active components, all
mode branches, positive/negative/zero/NaN amplitudes. Actual destination inputs
are finite; infinity destination/amplitude behavior is not covered. Report
artifacts/particle-init-spread-oracle.json. Native tests cover no-draw zeros,
known centered offset, negative direction baseline, NaN skip and error atomicity.

Full original constructor tool --library also captures439db0 entry/return and
compares native spread before checking native size+tail stages. All32cases pass;
16created and16explicit visibility rejects. Original still executes intervening
angular/list/resource stages, so this is not a full native constructor comparison.
Report artifacts/particle-constructor-native-spread.json. All8 ASan/UBSan tests
and PS4 static archive pass.

Next implement angular initialization43b31f..43b8ed, then integrate constructor
transforms, resource cache/allocation/list publication and VM type29. Existing
image resources and three verified numeric stages are ready for that integration.
HALO still stops type29; no PS4 executable/PKG or physical gameplay proof.


### Combined native particle numeric initialization and list ordering

Added messiah_particle_init_angles matching43b31f..43b8ed. It copies position
baselines, setsd5, and preserves accumulators/RNG when all three angular enable
words are zero. Signed-word perturbations process the second word first and
truncate signed halves toward zero. All axes share the166 angular-seed gate,
including Y/Z. The new messiah_particle_init_numeric runs spread, angles, size,
and tail in original order, publishing record and RNG together only on success.
Its input must already be transformed/resource-bound at439db0 entry; it is not
a full constructor and does not own legacy pointer slots.

check_particle_init_angles.py passes4096 whole-record/RNG comparisons against
original code; check_particle_numeric.py passes4096 combined comparisons with
all516 bytes and shared RNG exact. Reports are local artifacts/particle-init-
angles-oracle.json and artifacts/particle-numeric-oracle.json. Native tests
cover inactive angles, shared166 gate, and rollback after a late missing-image
failure even when spread already consumed RNG. All8 host ASan/UBSan tests pass;
PS4 static archive builds. This is still no executable/package/console proof.

Extended trace_particle_constructor.py audit:32 original full-constructor cases
compare native numeric stages, with alternating empty/nonempty particle lists;
16 create and16 reject visibility. Six additional cases independently disable
scene bytes16/17 with empty/nonempty lists. All38 pass. Existing list storage
is poison-filled and checked unchanged. At439db0 entry, global5c1e2c already
points to the new instance and instance200 points to the previous head. Failed
scene/visibility eligibility leaves list and RNG unchanged, increments5c1e20
once, and still binds template1f4 to the image header. Scene rejection occurs
before the visibility call and any allocation. These are original execution
observations with explicit cached image/identity transform and substituted host
allocator/visibility result, not native ownership or real scene visibility proof.
Report: artifacts/particle-constructor-native-numeric.json.

Next: integrate native constructor resources/transforms/ownership/list lifecycle
with these verified numeric stages, then VM type29. Preserve resource-before-
eligibility ordering; do not treat rejected creation as failure to resolve the
resource. Nondefault override path also allocates/copies an auxiliary array and
needs separate verification. HALO remains stopped at type29; playable native
PS4, rendering/audio/input/package and physical gameplay remain incomplete.


### Native particle ownership and image lifetime

Added opaque MessiahParticleList/MessiahParticle in particle.c. A capacity-bound
list owns prepared516-byte instance records and one retained PIK image reference
per particle; insertion prepends through native pointers, removal checks list
membership, destruction releases every image/instance. Serialized32-bit pointer
slots remain opaque data, never native pointers. No eviction or fabricated actor,
scene, transform or visibility decisions. This layer accepts records at439db0
entry, after those upstream constructor stages; it is not a full43af10 replacement.

Insertion copies input, retains the image, publishes the native node before the
numeric stages (matching observed original order), and commits shared animation
RNG on success. There are no callbacks during this interval; errors roll back
publication/ownership and preserve RNG/output. Frame views remain borrowed from
the instance-owned image. Handles must be live; no stale-pointer reuse guarantee.
Capacity is a native memory policy, not an inferred original particle limit.

ASan/UBSan ownership tests cover two instances sharing one image, caller image
release and source-buffer destruction, exact numeric record/RNG, full-list
failure, wrong-list removal, non-head removal, surviving image pixels and final
destruction. All8 host tests pass; PS4 static archive builds.

The original constructor audit now additionally decodes actual Twink6.PIK with
Explo.PAL, inserts the captured prepared record into the native owned list, drops
the caller image reference and clears source buffers, then compares all516
record bytes and RNG to the original returned instance. All16 creation cases
pass, alongside16 visibility rejects and6 scene-gate cases. Report:
artifacts/particle-owned-numeric.json. Original code still supplies pre439db0
inputs; no full native constructor, VM dispatch, particle update/render or PS4
executable/PKG/physical gameplay is claimed.

Next integrate template/resource cache, transforms, eligibility and auxiliary
override arrays with this owned list, then wire script type29 and world cleanup.


### Native particle vector preparation

Added messiah_particle_init_vectors, matching original43b242..43b317. A supplied
column-major affine matrix transforms position with translation (467080) and
direction without translation (467020), preserving original z+y+x extended
arithmetic order before float stores. Null matrix or nonzerofa copies vectors
unchanged. It writes word1f2=ffff and, when bytecd is nonzero, copies134..13f to
1c8..1d3 and current position/direction to48/6c history fields. No RNG consumption,
allocation, normalization or changes to owner/scene pointers.

New check_particle_vectors.py executes original code including both transform
functions without hooks:4096 randomized finite affine-matrix/vector cases,
null matrix and bypass flag, both history branches, exact whole516-byte result.
Invalid size preserves output. Report artifacts/particle-vectors-oracle.json.
Native regression checks rotation+translation, direction without translation,
history copies, sentinel, null/bypass and invalid-pointer atomicity.

Full constructor trace now captures43b242 input and compares native vector
preparation to original439db0 input. That native-generated record then enters
the owned native list and numeric stages with actual Twink6.PIK/Explo.PAL,
matching returned original record/RNG in all16 creation cases;16 visibility
rejects and6 scene-gate cases also pass. Fixture still supplies identity matrix
and explicit visibility/cache/allocator services. Report:
artifacts/particle-vectors-owned.json. All8 host ASan/UBSan tests and PS4 static
archive pass. No full native constructor/VM type29/PS4 executable yet.

Next: template cache binding and pre-vector constructor fields, auxiliary
override arrays, scene eligibility, then native world/VM type29 integration.
Matrix selection (root/bone/special modes) remains the caller's responsibility;
this stage executes a selected matrix only and does not fabricate one.


### Native particle image metadata resolution

Added messiah_particle_image_spec: validates the entire CMP, resolves template
index -> wordd0 header ID -> bounded NUL-terminated header payload path, returns
borrowed template/header/path spans plus header flags and header20 radius.
Original image branch is selected when ce==0 or d2!=0. Non-image branch and
zero ID return-2 explicitly; missing/malformed input returns-1; header flags30
reject with1. All nonzero returns preserve output. Legacy cached pointer slots
are ignored; no runtime cache or template mutation is claimed. Full image loader
and scene eligibility must follow this resource resolution in constructor order.

model_probe --particle now uses this native resolver instead of duplicating
path/header parsing. Real template41 still resolves header26 Twink6.PIK,8frames,
16x16 and6144 decodedRGB bytes. Native CMP tests cover image/non-image branch,
flags rejection, missing ID/header, unterminated path, invalid index/truncation
and output preservation. All8 host ASan/UBSan tests pass; PS4 static archive builds.

New tools/check_particle_image_spec.py checks all90 supplied CMP templates:
81 image specifications match original43af8e..43b068 with real440610 header
lookup, including header identity, low flags byte, radius, cached-image handle
and path. Nine non-image/zero-ID branches are classified unsupported by this
resolver and excluded from original image-binding execution. No rejected/missing
headers in actual81 image cases; synthetic native tests cover those paths.
Original execution explicitly starts with cold template cache slots and supplied
cached image handles; it does not execute42b1b0 file loading/atlas allocation.
Report artifacts/particle-image-spec-oracle.json. Original data remain local.

Next implement owned header-keyed image cache (shared across templates), then
pre-vector constructor fields/auxiliary arrays and VM/world integration. The
nine other-resource cases need their own original path. HALO type29 remains
unimplemented as a complete operation; no native executable/PKG or physical PS4
gameplay proof yet.


### Shared owned particle image cache

Added MessiahParticleImageCache bound to one immutable borrowed CMP lifetime.
Entries key by resolved header offset, preserving header identity across particle
templates; different headers do not merge merely because filenames match. A
caller-supplied loader owns file access/palette/per-image budgeting and transfers
one image reference to the cache. get returns a borrowed image and current
per-template spec; cache hits do not call the loader. Particles retain their own
references through list insertion and therefore survive cache destruction.

Cache metadata capacity is bounded and overflow checked, with no implicit
replacement. Failed loads are not cached, returned partial images are released,
and retry is supported. Resolver errors retain their codes; capacity/allocation
returns-3 and loader failure-4, preserving both outputs. The cache is explicitly
single-threaded/non-reentrant; CMP/context must outlive it. This is CPU image
ownership, not original42b1b0 atlas/GPU behavior or a mutable particle-template
cache. Metadata resolution currently revalidates CMP on each request; optimize
through a validated persistent index when integrating scene/world ownership.

ASan/UBSan tests cover shared header across two templates, exact one successful
load, failed loader returning a partial image then successful retry, full-cache
and invalid-index preflight without I/O, unchanged outputs and surviving particle
pixels after cache/CMP destruction. All8 host tests pass; PS4 static archive
builds. Model probe --particle now uses the cache and separated file-loader:
actual template41/header26 yields8frames16x16,6144RGB bytes,loads=1,cache_hit=yes.
Loader source image/palette buffers are freed immediately after decoding.

Next: integrate pre-vector constructor fields and auxiliary override arrays,
resource-before-eligibility sequence, then cache/list ownership into the world
and script type29. Nine other-resource template branches remain unsupported.
No full native constructor or playable PS4 executable/PKG/physical test yet.


### Particle script override identity and shallow variable copying

Resolved the constructor override path43bbe0:440650 searches signed actor IDs
in descriptor list5d25a8, then copies descriptor14 program pointer into template
184, descriptor10 variable-table pointer into180, and signed count0e into17c.
Original43b1bd allocates count*8 and copies ONLY variable descriptors into each
particle. Unlike actor constructor445780, it does not allocate/copy vector
payloads: type2/5 pointers still refer to the shared source template vectors.
Do not reuse deep-copy actor variable initialization for particles: it changes
observable aliasing. Disabled override(-1) clears instance180/184. Program
execution and reference lifetime are still pending native implementation.

New tools/check_particle_override.py executes43b0c5..43b210 with real440650,
actual CMP actor/variable records and substituted allocator.267 actor overrides,
2855 descriptors and171 shared vector pointers pass;162 actors have zero local
variables (original allocator called with size0; fixture returns a valid opaque
address). The program pointer is explicit opaque identity and is not executed.
Source variable storage is checked unchanged; all copied descriptors and
instance count/override/program fields match. Local report:
artifacts/particle-override-oracle.json.

Added messiah_particle_script_spec resolving initial descriptor/vector spans and
program ordinal, preserving sharing semantics without allocating runtime state.
The audit compares native metadata for all267 definitions. Added CMP function
messiah_cmp_find_actor_program using descriptor lookup without requiring a model
header. Initial reuse of messiah_cmp_find_actor failed on real script-only actor
definitions because that API also resolves model headers; separate lookup fixes
this without weakening existing actor model requirements. Disabled-1 returns1;
missing/out-of-range IDs and signed count overflow fail safely, output unchanged.

Native regression covers headerless scripts, exact spans/count, disabled override,
missing ID and no signed-word truncation. All8 host ASan/UBSan tests and PS4 static
archive pass. Next: owned script-template cache with shared mutable vector
payloads and per-particle descriptor tables, then bind program state into the
particle constructor/world/type29. Existing single-buffer actor variable layout
cannot preserve this sharing by merely cloning it. No complete native particle
script operation, executable/PKG or physical PS4 gameplay proof yet.


### Owned particle script resources with shared vectors

Added MessiahParticleScriptResource/State. Resource owns initial descriptors and
mutable vector payloads copied once from CMP; serialized vector pointers become
checked32-bit offsets. Each state owns only count*8 descriptor bytes and retains
the resource. Scalar writes remain private; vector writes resolve into shared
resource storage. Resource survives source CMP destruction and caller release
until the last state disappears. Program ordinal is metadata only; no compiled
program execution/ownership is supplied. Caller must create once per descriptor
identity and reuse it; a world-level resource registry is still needed.

Resource allocation has an explicit budget, state allocation is count-bounded
by validated signed16 variable count, refcount overflow is guarded. Invalid
vector index/type/offset preserves output. Table views are compatible with
scalar descriptor consumers but NOT the existing single-buffer actor vector
resolver; a split-storage VM adapter is still required. This avoids silently
changing original sharing semantics through actor-style deep copying.

Added messiah_particle_list_insert_script and borrowed script accessor. It
creates the per-particle state before publication/numeric initialization, rolls
back both image and script ownership on failure, and destroys state on removal
or list destruction. Existing list_insert delegates with no script. Record
legacy pointer fields remain opaque; the attached native state lives separately.

Native ASan/UBSan tests check scalar isolation, both vector types, shared writes,
invalid/corrupt offsets, caller resource/CMP destruction, surviving sibling and
particle state, and final list cleanup. Extended original override oracle builds
534 native states from all267 real definitions and compares2855 normalized
variable descriptors and171 shared vector payload pointers against original
constructor copies. Includes162 zero-variable definitions. PASS report:
artifacts/particle-script-owned-oracle.json. All8 host tests and PS4 static
archive pass; no script execution or console evidence is claimed.

Next integrate shared script-resource identity and split vector storage with VM,
then complete constructor pre-vector owner fields/eligibility and type29 world
service. No native executable/PKG or physical PS4 gameplay proof yet.


### Particle vector VM service for split storage

Added messiah_particle_vector_operation with explicit particle state, ordinary
global variables and optional known position. It validates the active scalar
scope matches the state's private descriptor table and supplied globals, then
uses the existing parameter remapping and vector arithmetic with a storage
resolver. Particle locals resolve through shared resource vector storage;
globals retain normal actor layout. Existing messiah_vector_operation is a
wrapper over the same implementation with its original storage resolver.
No public struct ABI changes to ActorVariables or ScriptCalls were needed.

Supported type18 suboperations remain10/15/25/26/27/32/33. All operand ordering,
sequential alias behavior, float rounding and angle arithmetic are unchanged.
This does not yet adapt InitActor, light or nested particle operand decoders to
split-storage locals, and does not implement a particle scheduler or full VM
engine context. Unsupported operations still fail explicitly.

New native integration loads a synthetic CMP program and runs it through
messiah_run_script_calls with actual owned particle script state: vector add
writes shared payload visible to a sibling, then vector-X-to-scalar affects only
the active instance's descriptor. Parameter remapping from a global vector to a
local shared vector also passes; wrong active scope preserves vector bytes.
All8 host ASan/UBSan tests pass; PS4 static archive builds.

Regression against original after shared implementation refactor:8192 vector
cases (5461 parameter cases) and4096 angle/vector33 cases pass exactly. Reports
artifacts/vector-split-storage-regression.json and
artifacts/vector-angle-split-storage-regression.json. These original comparisons
exercise normal actor storage; split-storage VM integration is established by
the native test, not claimed as original full particle script execution.

Next integrate resource identity, program ownership and remaining constructor
fields/eligibility into particle world service/type29. Actual activation,
particle update/render, PS4 executable/package and physical gameplay remain
incomplete. This adds a VM service, not an automatically scheduled particle.


### Original particle entry and selected-scene gates

Added messiah_particle_entry_gate, to run BEFORE any resource lookup. For mode0
and signedword15c<=2, global4f7124>=2 rejects and increments the original reject
counter. Nonzero mode skips this first gate. Then ordered nonzero global5bce18
with template byte18c!=0 rejects silently, without counter increment. Zero and
unordered(NaN)5bce18 pass; unordered4f7124 also passes the first gate. Numeric
constant809978 is float2;809980 is double0. Wider meanings of both globals are
not assigned by the native API. Returns0 continue,1 silent reject,2 counted
reject,-1 invalid; caller owns the counter and later resources/RNG.

Added messiah_particle_scene_gate AFTER resource binding and scene selection:
missing, disabled or unloaded selected scene returns2 counted reject; valid
scene+nonzero mode returns0 (visibility bypass); valid scene+mode0 returns3
requiring real visibility service before allocation. It neither chooses the
owner/fallback scene nor fabricates a visibility result. Owner scene path checks
loaded then enabled; fallback-selected path checks enabled then loaded; neither
has intervening callbacks or mutations.

New tools/check_particle_entry_gate.py executes original43af10 until resource
lookup or rejection epilogues, no substitutions:4096 cases include signed-word
boundaries, mode0/1/255, byte18c, float threshold neighbors, signed zeros, NaNs
and infinities.1973 continue,1619 silent rejects,504 counted rejects. Also54
selected-scene cases execute43bdc7..allocation/rejection/visibility branches.
All pass and records remain unchanged. Report:
artifacts/particle-entry-gate-oracle.json. Native tests exercise gate precedence,
NaNs, signed negative fields, absent/disabled/unloaded scenes and visibility
requirement. All8 host ASan/UBSan tests and PS4 static archive pass.

Next compose these gates in constructor order with resource caches, actual
scene lookup/visibility services, owner fields and owned instances. Do not move
scene checks before resource binding, or treat visibility-required as allowed.
Full type29/world integration, particle update/render and executable/PKG/physical
PS4 gameplay remain incomplete.


### Particle identity field initialization and combined constructor tail

Added messiah_particle_init_identity for original43b136..43b242 writes on a
copied resource/script-bound template. Explicit32-bit opaque bindings populate
scene0,owner10,transform14,previous200,mode101,group102; byte100 clears. Disabled
override clears180/184; enabled override replaces180 with per-instance variable
token and preserves template184 program token. Tokens are never native pointers
or dereferenced by these stages. Caller owns actual scene selection, resource
lifetime, variable allocation, profiling and native list publication. Template
script metadata must already be resolved before this stage, as in original.

New tools/check_particle_identity.py executes original copy/list/identity stage
with allocator substitution and profiling disabled.4096 randomized records,
owner/null-owner scene paths, modes/groups, enabled/disabled overrides and0..8
variable descriptors compare whole516-byte results exactly; original list head
and copied variable data also checked. Local report:
artifacts/particle-identity-oracle.json. Native regression checks bindings,
disabled/program-preserving branches and invalid-size atomicity.

Full constructor trace now captures the resource/script-bound template at
43b136 and applies native identity, vectors and owned-list numeric init in one
sequence; original only supplies the bound template plus explicit resolved
bindings. Whole returned record and RNG match in16 creation cases, with16
visibility rejects and6 selected-scene rejects also passing. Actual Twink6 image
ownership remains exercised. Report artifacts/particle-identity-vectors-owned.json.
This is broader than prior captures at43b242/439db0 but still NOT full native
resource/gate/scene orchestration. No original profiling counters implemented.
All8 host ASan/UBSan tests and PS4 static archive pass.

Next compose entry gate, mutable template resource/script binding, selected-scene
and actual visibility services, and this complete post-copy pipeline in native
constructor/world/type29. Mutable template caches matter when alternating script
overrides: preserve source metadata changes rather than copying pristine CMP
for every spawn. PS4 executable/PKG and physical gameplay remain incomplete.


### Persistent particle script-resource identity

Added MessiahParticleScriptCache bound to one immutable CMP. Each signed actor
ID resolves to the first matching descriptor and owns one shared script resource.
Repeated lookups reuse that exact resource, including mutable vector payloads;
changing override A->B->A therefore preserves A's shared vector values. Separate
IDs keep separate resources even if initial data match. Output resources are
borrowed; particle states retain them independently and survive cache destruction.
No compiled program ownership/scheduling is added by this cache.

Capacity bounds entries; a separate per-resource budget bounds initial variable
storage. Invalid/out-of-range ID and disabled-1 are handled before lookup; cache
hits allocate nothing. Full cache returns-2 before loading another resource;
failed creation leaves cache/output unchanged. No eviction. Source CMP must
remain immutable/alive until cache destruction, while copied resource bytes and
existing states no longer depend on CMP. Like image cache, non-reentrant single-
threaded runtime ownership is the intended use.

ASan/UBSan regression checks A->B->A identity, shared mutation across later
states, independent B vectors, disabled/out-of-range requests, full-cache output
preservation and surviving states after cache/CMP destruction. All8 host tests
and PS4 static archive pass. Original override audit now obtains all267 native
resources through this cache (two lookups each, same identity), creates534
states and retains exact2855 descriptor/171 vector comparison with original.
Includes162 zero-variable definitions. PASS local report:
artifacts/particle-script-cache-oracle.json.

Next compose mutable particle-template bindings and constructor ordering with
image/script caches and the existing post-copy pipeline. Resource identity is
now available across separate spawn requests; full type29/world activation,
actual visibility integration, update/render and PS4 executable/PKG/physical
verification remain incomplete.


### Mutable particle template script-cache transitions

Added messiah_particle_template_script, original43b0c5..43b136. Matching signed
ID152 and nonzero cached program184 preserves all fields. Otherwise resolved
source installs program184, variables180 and count17c; changed override updates
152. Disabled-1 clears only program184 and sets152=ffff, preserving source180
and count17c. Instance init_identity later clears its own180/184. A zero program
causes repeated source resolution even for the same ID, as original. This
mutable template must persist between spawn calls rather than being reloaded
from pristine CMP on every spawn.

API consumes explicit opaque source-resource tokens, never native pointers.
Missing required binding returns-2 with no mutation so caller can resolve the
actual script resource. Invalid/out-of-range ID or count>32767 fails atomically;
original valid-reference path is reproduced, not its null-dereference failure.
Cached and disabled paths ignore supplied source because original does not read
it. No variable allocation or RNG consumption is performed by this stage.

New check_particle_script_binding.py executes original stage and440650 without
substitutions:4096 full-record comparisons including sequential requests,
411 warm-cache hits,3008 resolutions and677 disables. Native tests verify source
metadata persists on disable, matching cached ID ignores a changed source,
zero-program re-resolution and invalid-input atomicity. Report:
artifacts/particle-script-binding-oracle.json.

Full constructor comparison now starts native work at template state43b0c5:
script binding -> identity -> vector preparation -> owned numeric instance.
Original supplied image/scene decisions remain upstream.16created cases match
entire returned record/RNG,16visibility rejects and6scene rejects also pass.
Report artifacts/particle-template-script-owned.json. All8 host ASan/UBSan tests
and PS4 static archive pass.

Next implement mutable image-template cache binding, then compose entry gate,
resource/scene/visibility sequence and this verified post-allocation chain into
native constructor/type29. Nine non-image resource branches and real scene
visibility remain separate unimplemented work. No executable/PKG or physical
PS4 gameplay proof yet.


### Mutable particle image-template cache binding

Added messiah_particle_template_image, original43af8e..43b068 image branch.
Always sets d3=f2 and, when ce==0, d2=1. A bound header with missing cached image,
or empty template image with nonzero header ID, requires fresh lookup. Warm
binding refreshes only template1f8 from the bound header's current cached image;
it preserves d4 flags and104 radius. Fresh lookup stores header1f4/low flagsd4,
rejectsflags30, otherwise storesimage1f8 andradius104. Missing header rejects
after prefix mutations; flag rejection retains header/flag changes. Thus these
valid original rejections intentionally do not roll back template mutation.

API takes opaque cached-image/resolved-header tokens, never dereferences legacy
slots. Missing required resolution returns-3 without writes; unsupported non-
image/cold-zero-ID returns-2; invalid inconsistent null-header/image cache fails
rather than reproducing a null dereference. Caller must resolve the actual
bound header's current image, not assume template1f8 remains authoritative.
No file loader/atlas or native ownership changes are performed by this stage.

New check_particle_image_binding.py executes original branches/real440610 with
explicit cached image metadata, no substitutions:4096 exact full-record cases,
536warm,1226resolved,2334missing/flag rejects. Bothce image branches covered;
actual image loader42b1b0 is not executed. Native tests cover warm metadata
preservation, partial writes on rejection, missing header and unsupported path.
Report artifacts/particle-image-binding-oracle.json.

Full constructor trace native chain now begins with the original CMP template,
then native image binding -> script binding -> identity -> vectors -> owned
numeric instance. Intermediate original records are comparisons only, not native
inputs. Explicit resolved image/scene/owner tokens and identity matrix still come
from the controlled fixture; actual cache/scene orchestration remains pending.
All16created records/RNG match, plus16visibility and6scene rejects in original
trace. Report artifacts/particle-template-image-owned.json. All8 host ASan/UBSan
tests and PS4 static archive pass.

Next compose this complete record-building chain with entry/scene gates, actual
image/script caches, mutable template storage and visibility services into one
native spawn operation, then world/type29 dispatch. No playable executable/PKG
or physical PS4 gameplay proof yet.


### Native image-branch particle spawn entry

Added messiah_particle_spawn, composing the verified stages into one native
creation operation. Order: entry gate; image service and mutable image binding;
owner/fallback scene service; selected-scene gate; required actual visibility
service using selected owner-root visibility matrix (separate from spawn matrix);
capacity preflight; script resource service and mutable script binding; instance
identity/vector preparation; owned list insertion and shared RNG numeric init.
No default-visible fallback. Nonzero mode bypasses visibility only after a valid
loaded/enabled scene. Signed nonzero visibility results accept as original.

Caller supplies persistent mutable template, native list/shared RNG/reject count,
request bindings and image/scene/visibility/script services. Services own caches
and real world resolution; they must not reenter or mutate constructor state.
Counter increments only for counted rejection and wraps uint32. Success returns
an owned list instance; rejection/error preserves output/list/RNG while original
partial template/cache effects remain. Unsupported non-image templates return-2;
capacity/allocation returns-3. Native script state is independently retained.
Opaque identity tokens are caller-managed, not cast native pointers.

New C integration uses decoded PIK and actual script resource cache. Verifies
entry rejection invokes no services, image precedes unloaded-scene rejection,
visibility rejection leaves RNG untouched, missing visibility fails, negative
visibility succeeds, visibility uses translated owner-root point while spawn
position uses separately selected matrix, nonzero mode bypasses visibility,
script state attachment, full-list preflight before script resolution and final
image/script lifetime after cache destruction. All8 ASan/UBSan tests pass;
PS4 static archive builds.

Full original constructor audit now additionally calls this SINGLE native spawn
entry from pristine template41, with controlled image/scene/visibility services,
actual decoded Twink6 image, identity transform and original seed. All16 created
cases match all516 bytes and final RNG; callback order is image,scene,visible.
Original audit also retains16visibility rejects and6scene rejects; those are not
claimed as native comparisons in the Python audit (native rejection ordering is
covered by C integration). Report artifacts/particle-native-spawn.json.

This is a composed image-branch constructor with explicit services, not world
integration or actual visibility proof. Profiling counters and nine non-image
resource paths remain unsupported. Next provide world-backed service adapters,
persistent mutable template storage and stable tokens, then wire script type29
and advance the real HALO diagnostic. Actual particle scheduling/update/render,
playable PS4 executable/PKG and physical gameplay remain incomplete.


### Native particle sphere visibility against clipping planes

Added messiah_particle_visibility reproducing43ef60 with prepared planes and
420200's extended z+y+x+d dot-product order. Null/current scene uses five camera
planes e0..120. Secondary scene uses four cached clip planes4c..7c; original then
evaluates camera120 but discards its result. Native omits that unused evaluation
(no floating-environment side effects modeled). Each relevant distance must be
strictly greater than -radius; equality and unordered comparisons reject. No
plane normalization or radius clamping. Invalid pointers preserve output.

New check_particle_visibility.py runs complete43ef60/420200 without hooks or
substitutions:8192 cases, including null/current/secondary scenes, random finite
planes and points, exact boundaries, negative radius, NaN/infinity and fifth-
plane divergence.7745reject/447visible, all native results match. Secondary clip
object is explicitly supplied; lazy47e040 construction is not implemented here.
Report artifacts/particle-visibility-oracle.json. Native tests cover boundary,
secondary fifth-plane bypass, NaN rejection and invalid-input preservation.

Full constructor trace adds8 cases executing real43ef60 instead of replacing
visibility: supplied camera planes make4visible and4rejected. For the4created
cases native spawn's service invokes the new geometric implementation. Combined
native whole-record/RNG comparison now covers20created cases (16 controlled
visibility plus4actual geometric tests). Original rejection cases still have
no native comparison in this Python audit; C tests cover native ordering/errors.
Report artifacts/particle-native-spawn-visibility.json. All8 host ASan/UBSan tests
and PS4 static archive pass.

Next obtain live camera planes and implement secondary-scene clipping setup
47e040, then supply world scene/resource adapters and wire type29. Geometry is
verified on explicit plane inputs, not on an actual running game camera. Native
constructor exists, but world activation, particle update/render and playable
PS4 executable/PKG/physical verification remain incomplete.


### Secondary-scene clipping plane construction (47e040)

Added messiah_particle_scene_planes. Inputs map directly to original signed
model words34/36/38/3a, camera projection+a8, row-major camera rotation+b0 and
camera origin+40. Computes four world planes corresponding to clip4c..7c.
The projection scale is 1/(projection*float0.001), with extended intermediates;
ray z=1000. Preserves original quirk:420040 normalizes the FIRST ray twice
(47e110 and47e136); the second ray remains unnormalized until cross products.
Cross axes are +X,+Y,-X,-Y; resulting normals are normalized, transformed by
4204b0 row dots, then plane offsets are negative dot with camera origin.
Float stores and extended operation order preserved. No allocation/cache
invalidation/world lookup; null inputs fail atomically. Output staged locally.

New tools/check_particle_scene_planes.py executes complete original47e040 and
math helpers without hooks, with an existing clip object.4096 finite cases
cover signed16 bounds, zero bounds, positive/negative nonzero projections,
identity/arbitrary finite rotation and translated origins. All64 output bytes
match; surrounding clip bytes remain intact. Both implementations then consume
the generated planes in sphere visibility:1943reject/2153visible, all agree.
This tests supplied camera state, not a live game camera; exceptional projection
values and allocator path are not covered by this oracle.
Report artifacts/particle-scene-planes-oracle.json. All8 host ASan/UBSan tests
pass; PS4 static archive builds (no executable or package).

Next connect persistent scene clip caches and camera state to world services,
identify when original invalidates/recomputes model70, and wire particle type29.
No world activation, particle update/render, playable PS4 executable/PKG or
physical gameplay verification is implied by these geometry tests.


### Camera view construction and scene clip refresh evidence

Original47ad9d calls47e040 unconditionally for each enabled/loaded scene in the
render scene loop (47acf0..47ad9d), reusing the allocated model70 clip object.
Thus cached planes are not permanently tied to their first camera snapshot.
Particle43ef60 only calls47e040 when model70 is null (43f042..43f058); otherwise
it consumes the last prepared planes. Native frame integration must preserve
that producer/consumer ordering, not automatically recompute on every particle.
The4810e1 zero write occurs in scene loading/initialization, not evidence of a
per-frame invalidation policy. Other model70-looking writes require type/context
inspection before being treated as scene clip lifecycle operations.

Added messiah_camera_view matching complete420820: camera40 origin,64 target,
88 up produce twelve floats atb0. Normalize target-origin; normalize cross of
forward/up; use forward cross side as vertical; assemble transposed basis and
compose negative-origin translation through existing4670e0 native math. Zero
and parallel vectors preserve original degeneracy, without a fabricated axis.
Finite inputs/results required; invalid inputs preserve output; alias supported.
This is separate from script-visible MessiahCameraState and does not invent
follow-camera defaults or derive a target from actors.

New tools/check_camera_view.py executes full420820/math helpers without hooks:
4096 finite cases, all48 output bytes exact, surrounding camera bytes preserved.
Covers coincident origin/target, parallel and zero up, arbitrary finite values,
and native input/output alias plus invalid-pointer/NaN output preservation.
Each generated view then feeds full original47e040 and native scene planes;
all64 plane bytes match too. Report artifacts/camera-view-oracle.json.
All8 host ASan/UBSan tests pass; PS4 static archive builds.

Next trace camera plane producer e0..120 and camera-follow/target selection,
then connect explicit frame camera/scene state and particle VM type29 services.
No live game-camera integration, playable executable/PKG or physical PS4 proof.


### Camera world clipping planes (481250)

Added messiah_camera_planes from camera angular fieldsa0/a4, viewb0 and origin40.
Produces five world planese0..120. Preserves original constants, double spills,
x87 cosine and extended dot/offset order. Horizontal angle is double-rounded
before cosine; vertical first cosine uses extended angle, complementary cosine
uses its double spill. Side normals are (+cx,0,sx),(-cx,0,sx),(0,-cy,sy),
(0,cy,sy), transformed via4204b0. Fifth normal copies view[2,5,8]. All offsets
are negative dot with origin: original local near plane18c=-4 is NOT subtracted
from world plane12c. No far-plane invention. This API returns only world planes,
not original140..18c scratch mutations. Finite inputs/results required; invalid
pointers/nonfinite inputs preserve output and input/output alias is supported.

Extended tools/check_camera_view.py now runs actual420820 ->47e040 ->481250 ->
43ef60 on supplied state, without hooks.4096 cases match all48 view bytes,
all64 secondary-scene plane bytes and all80 camera plane bytes. Current-scene
visibility1407reject/2689visible, all native results agree. Camera angles finite
within +/-179 plus0/90; includes earlier zero/parallel-vector cases. Added camera
plane alias/error atomicity checks. artifacts/camera-planes-oracle.json PASS.
All8 host ASan/UBSan tests pass; PS4 static archive builds.

Ordering caveat: original render path calls481250 at47ab86 BEFORE420820 at47ac58,
then47e040 at47ad9d. Our oracle composition verifies function inputs/outputs,
not that chronological frame path. Upstream420ed0 (47ab7e) and other camera
updates must be traced before wiring a frame host; do not assume all planes use
a freshly recomputed same-frame view. Next establish camera state ownership and
that ordering, then connect world services and particle type29. Actual camera
follow, world activation, particle render/update, executable/PKG and physical
PS4 gameplay remain unverified/incomplete.


### Camera projection producer420ed0

Added MessiahCameraProjection and messiah_camera_projection: input angular field
(global4f74e0 at47ab72) and signed camera10/14 dimensions producea0/a4/a8/ac.
Original scale is float(tan((90-angle)*2*0x1.1df46a2529e84p-7)*0.5*height).
Horizontal angular field is float(90-atan(2*stored_scale/width)*180*
0x1.45f306dc9c709p-2); inverse is float(1/stored_scale). x87 fptan/fpatan retained
on x86, libm fallback elsewhere. Initial inverted ratio was rejected by oracle
and corrected before delivery. API requires positive dimensions, finite input
and outputs, nonzero scale, and angle within x87 tangent instruction range;
otherwise preserves output. Native policy rejects invalid projection rather
than publishing division-by-zero state; no claimed oracle coverage there.

Extended camera oracle executes full420ed0 for4096 positive dimension cases
(1..8192), angles1..89: all16 projection bytes exact. Generated projection feeds
secondary-scene planes and half of camera-plane cases. Complete view/plane
comparisons remain exact; consumer visibility1674reject/2422visible all agree.
Native invalid cases include zero/negative dimensions, NaN, zero scale at90
and huge out-of-instruction-range angle. Report camera-projection-oracle.json.
All8 host ASan/UBSan tests and PS4 static archive build pass.

Ordering evidence:420ed0 does not touch viewb0;465620 only publishes renderer
surface/dimension globals, also not the view. Thus render-path481250 consumes
the supplied existing view before later420820 recomputes it. Caller44406b is
another420820 producer to trace next, along with actual camera ownership/follow.
Do not silently reorder these stages in a future frame host. VM type29/world
particle services, actual camera loop, rendering/update, executable/PKG and
physical gameplay remain incomplete.


### Script camera property interpolation in camera update

Traced444034..444070: when actor715398 and camera4fda4c exist, calls
4bfad0(actor,camera),4bebb0(camera),then420820(camera). This is another camera
view producer, not evidence that481250 always uses a freshly recomputed view.
4bfad0 also contains its own420ed0/481250 calls; full camera lifecycle needs
these paths and script/collision state, not just one renderer call sequence.
4bebb0 includes camera collision42b0d0, conditional snap/vector smoothing,
property smoothing, debug/input overrides and optional translation offset.

Added messiah_camera_interpolate_properties for actual4befff..4bf09f stage.
Maps desired/current pairs onto existing MessiahCameraState, updating in original
order:distance,target_distance,angle,target_angle. Each divisor is float(speed*8)
from camera1a0; current+=(desired-current)/divisor uses extended intermediates
and one float store. Zero/NaN divisor leaves values untouched (original x87
unordered branch); no clamp for negative/infinite divisor or property values.
Requires all four desired/current pair validity flags; unknown state fails
without mutation. Caller must select original non-snap branch; this does not
pretend to implement4bebb0 collision or its snap/vector-smoothing selection.

New check_camera_interpolation.py executes full original block and real43ec40
without hooks.4096 cases compare entire512-byte camera fixture, not only changed
fields; finite properties, positive/negative/zero/NaN/infinite divisor cases
all match. Actual type15/16 native state mutators feed interpolation too.
Added ASan/UBSan integration in test_camera_pairs: actual loaded script executes
Camera command, then current pair advances123/45 ->133/50 toward203/85 atspeed1;
target pair stays unchanged. Missing current validity rejects atomically and
zero divisor preserves state. All8 host tests pass; PS4 static archive builds.
Report artifacts/camera-interpolation-oracle.json.

Next implement4bebb0 camera motion/collision and4bfad0 target selection with
explicit world context, then integrate camera frame ownership and particle29.
The4bebb0 vector smoother43ec70 uses reciprocal-multiply unlike scalar43ec40
(direct division), so do not share a rounding-changing implementation. No
playable native executable/PKG or physical gameplay proof yet.


### Camera position/target motion branch4bedff..4befa6

Added MessiahCameraMotion/Controls and messiah_camera_motion_step with actual
branch selection after caller resolves camera collision desired position.
Direct copy if interpolation disabled, fixed source present, or special_mode
and special_flags bit0. Otherwise fixed_smoothing chooses divisor6; normal path
compares distance(position-reference34) to extended5b1968*5b1934. At/below
threshold divisor13; above threshold use13-squared(position-desired)*float
0.00033333332976326346, min5, with original double spill. Present actor lacking
flag20000 forces13; actor with flag caps at9. Convert divisor tofloat before
original43ec70 reciprocal-multiply updates both position40 and target64.
Returned snap byte matches stack9c used to skip subsequent property smoothing.
No clamps replacing original behavior. Finite vectors/threshold controls required;
null/nonfinite inputs fail before output publication. Inputs are explicit world
snapshots, not invented defaults or a replacement for target/collision logic.

New check_camera_motion.py executes original4bedff..4befa6 with real43ec70,
no hooks.8192cases compare entire512 camera bytes and snap flag.5120smooth,
3072snap. Divisor coverage:6=1024,5=991,13=2210,9=599,adaptive=296. Includes
zero movement, exact zero-threshold equality and all three direct-copy causes.
Report artifacts/camera-motion-oracle.json. Native ASan/UBSan integration feeds
updated position/target into camera_view, checks direct copy and error atomicity.
All8 host tests pass; PS4 static archive builds.

Next implement prior4bebb0 collision path42b0d0 and target selection4bfad0 with
real world context; preserve its post-motion input overrides/property stage/
optional translation. This is not full camera update, game scheduler or a
playable PS4 executable/PKG. No physical gameplay proof.


### Regular camera clearance with real world collision adapter

Added messiah_camera_clearance matching4beca1..4bedff regular branch. Starts
from desired camera4c; ray endY=desiredY-clearance1c4. A first miss preserves
original desired position (does not adopt miss response). A first hit starts a
second ray at first response, endY=responseY+clearance; always uses second
response minus5Y, regardless of another hit. Both are all-scene kind1/radius0/
mode0 queries. Flag pointer persists across queries; original42a270 ORs contact
bits into it. Zero clearance skips only when original5d2574 control is enabled.
Finite inputs/responses required; missing callback or late error preserves
corrected output and flags, while callback side effects cannot be rolled back.

Added messiah_world_camera_clearance using existing messiah_world_move with
actual scene registry, workspaces and budgets. Requires kind1/mode0/iterations1;
per-ray scene budget, carries first query flags to second. Initial serialized
geometry/material scope remains: dynamic poses/cache/linked objects unsupported.
This is the regular camera-mode branch; negative-mode alternative4bf336 onward
and prior source-position overrides are not silently folded into it.

New check_camera_clearance_rays.py compares original branch with ONLY42b0d0 scripted.
4096cases match exact start/end/scene/kind/mode arguments, incoming/returned
flags, output position and skip gate.512zero-call,1195one-ray,2389two-ray cases.
Second-query failure preserves outputs in native test. It is orchestration
proof, not proof of original geometry internals. Report camera-clearance-rays-oracle.json.

Native ASan/UBSan integration exercises actual world collision on a rotated3DX
triangle floor, with first hit/reverse query, disabled-scene miss, budget failure
atomicity and zero-clearance bypass. Fixture must clear translation-only flag
200000 and supply matrix translation when rotating; this was corrected after
initial fixture miss. All8 host tests pass; PS4 static archive builds.

Next combine camera source selection/regular-vs-negative collision gates,
motion and property stages using actual world camera ownership, then advance
particle type29. No full camera-follow update, playable executable/PKG or
physical PS4 gameplay proof is implied.


### Alternative camera obstacle sweep and material-query correction

Added messiah_camera_obstacle_clearance for4bf35d..4bf47b followed by regular
clearance. Caller selects negative mode with7fddb8/b4/b0 allclear. Sweep end is
float(desired4c+global7fdd8c), start camera34 withY=(referenceY-50)-5 and single
float store. Service contract is all-scene radius5/mode1/iterations1/flags0;
material query kind is actual world global5b1930, not an argument guessed from
iteration count. Adopts sweep response position; if post-query fraction5b1934
is strictly below.25, adjusts current target64 by subtracting direction5b195c*
((.25-fraction)*scale5b1968), extended intermediates. Then regular clearance
runs from sphere response; final flags OR sphere and ray flags. Native outputs
are atomic on failure; callbacks still own their query state/side effects.

Important correction to prior regular-clearance notes: the literal1 at original
42b0d0 stack18 is ITERATION COUNT, not material query kind. Query kind lives in
global5b1930 and is not set by42b0d0/42a270. Removed erroneous kind1 restriction
from world_camera_clearance; it now accepts explicit kind0/1 from world state.
Updated hook argument names and header contracts. Real floor test sets material
bit2: kind0 correctly misses and kind1 hits. This verifies material filtering
through the actual world adapter, not merely function parameter acceptance.

New check_camera_obstacle.py runs original4bf35d through4bedff, substituting only
sphere42a270 and ray42b0d0 services.4096cases:1659target shifts,512no-vertical-ray,
1195one-ray,2389two-ray. Exact query vectors/flags, corrected position and current
target agree, including fraction.25 equality. Native failed sweep preserves all
outputs. Native integration also feeds corrected position/current target into
motion stage. Regular4096ray oracle stillpasses. All8 host ASan/UBSan tests and
PS4 static archive build pass. Report artifacts/camera-obstacle-oracle.json.

The alternative sweep currently requires an explicit collision service; it is
not yet wired to live world state. Next add world adapter with actual post-query
direction/scale/fraction carry (especially zero-length sticky fraction), combine
mode gates and motion/property stages, and integrate particle29. No full camera
follow, executable/PKG or physical PS4 gameplay proof.


### Alternative camera collision wired to native world queries

Added messiah_world_camera_obstacle_clearance. Uses actual all-scene world_move
for radius5/mode1 sphere, then radius0/mode0 clearance rays, with one iteration
and caller-owned material kind0/1. Per-query budgets. A staged last_query carries
previous fraction/normal/response marker across queries, including zero-length
sweeps that do not initialize a new fraction. Sphere contact uses actual returned
position/direction/scale/fraction. First ray starts fresh ray flags; second ray
inherits them. Combined sphere/ray flags returned separately from last_query's
last-call flags/counts. Entire public result and last_query roll back on any
error; traversal scratch remains expendable. Inputs/outputs must be disjoint.
This is initial serialized geometry/materials, not dynamic object/cache support.

Actual3DX floor integration tests cover sphere hit with no clearance rays,
sphere plus ray miss, and sphere plus two rays (last ray moves upward). Sphere
ends atY8 in fixture. Clearance6 ends exactly on floorY2 and misses; clearance7
crosses floor and invokes return ray. Thus combined sphere flags stay nonzero
even when last ray flags arezero, which the test checks. Empty-scene zero-length
sweep preserves supplied fraction.125,normalY.75,marker123 with scale0/no query,
and leaves target unchanged. Late ray budget failure after successful zero-
length sphere preserves last_query, corrected position,target and flags.
All8 host ASan/UBSan tests pass; PS4 static archive builds.

Next integrate regular/alternative mode gates, desired-position overrides,
motion/property stages and final offset into an owned world camera update.
Actual target selection4bfad0 and frame lifecycle/particle29 still incomplete.
No playable executable/PKG or physical PS4 gameplay proof.


### Composed native world camera core step

Added MessiahCameraUpdate (motion, script properties, reference/desired pair,
obstacle offset, translation/mode and property speed), controls and
messiah_world_camera_step. Selects alternative collision iff signed mode<0 and
7fddb8/b4/b0 controls are allzero; otherwise regular clearance. Uses owned staged
query context for either path. Motion receives LAST query scale/fraction, not
stale/pre-query controls thresholds. Then updates script properties only when
motion did not snap, then adds camera1e0 translation only for1f0==1. Entire camera,
last query, combinedflags and snap output publish together; scratch expendable.
Ground-clearance validity required; other script-pair validity required only
when smoothing executes. config.mode is selected per sphere/ray; actual caller
material kind and one iteration remain required.

This is the core sequence, not whole4bebb0 or a frame scheduler. Caller must
supply already-selected desired/reference/target and pre-collision overrides.
Debug/input freeze toggle4befa6 and its globals are outside this step. No view
or projection recomputation is silently inserted (original order matters).
Camera state is explicitly caller-owned; it is not yet the active world camera.

Native ASan/UBSan integration verifies previous query scale100/fraction1 drives
divisor13 despite control threshold0; position/target advance0->5 then final
translation2 gives7, and desired script distance80 advances current0->10. Missing
smoothing property validity fails late while preserving camera/query/output
flags. Actual floor negative-mode sphere path hits and snaps with only clearance
property known; alternative bypass chooses regular zero-clearance/no-query path
and snaps directly to desired position. Existing tests retain both real sphere/
ray paths, material modes, sticky state and collision errors. All8 host tests
pass; PS4 static archive builds. No new whole-original-frame oracle is claimed.

Next supply actual actor-driven target selection4bfad0 and source override state,
then connect owned camera updates into game frame lifecycle and particle29.
Playable executable/PKG and physical PS4 gameplay remain incomplete.


### Ordinary actor-driven camera targets

Implemented messiah_camera_actor_follow for original4c0890..4c0a0f.
Inputs are actor position18, orientation78 (translation ignored), unsigned
height19c, camera Euler94 and valid CURRENT camera/target pairs. Builds
420c40 Euler rotation, then420220(orientation,rotation). Transforms offsets
(0,current_angle,current_distance) and (0,current_target_angle,current_target_distance)
with467020, adding actor position after each float vector store. Thus pair
angle fields are vertical offsets in this branch, not angular rotations.
Reference is actor position with Y+50; clearance is unsigned height+current_angle.
Finite used inputs/results only, staged output supports aliasing/atomic errors.

New tools/check_camera_follow.py executes original block with real helpers,
no hooks. 4096 cases match all40 output bytes exactly; unrelated camera bytes
remain unchanged. Includes zero Euler cases, arbitrary orientation matrices,
full uint16 height range, negative offsets and native alias/error checks.
Host integration drives follow from type15/16 setters into motion and view;
all8 ASan/UBSan tests pass. PS4 static archive builds.

Scope remains ordinary branch only: caller must select it. Full4bfad0 mode
selection, linked-actor override and common tail4bfbd5 are not implemented here.
Next inspect common tail and integrate actual world-owned camera source state,
then frame lifecycle and particle29. No playable executable/PKG or physical
PS4 gameplay proof.


### Camera residual orbit before collision/motion

Added messiah_camera_orbit for4bfbd5 gates and4bfc83..4bfe56, stopping at
4bfbdd. Global7fdde8/ec/f0 residual Euler angles decay then rotate desired4c
around actor18, leaving desired target70/reference34 unchanged. Bypass is OR
of7fddb8/b4/b0. Allzero angles skip entirely. Player+8 bit20000 selects float
0.63 multiplier; otherwise factor is extended 0.93f-((10-response7fdde4)*0.1f)*0.3f.
Only that latter branch writes sticky float7fdd88, and all three multiplies use
the unrounded extended factor. Stored second angle clamps to[-1024,1024].
Subtraction, transformed vector and position addition each retain original
float stores. Native outputs atomic on errors; used finite inputs required.

New check_camera_orbit.py:4096 exact comparisons of12 position bytes,12 residual
angle bytes and4 sticky factor bytes, real original rotation/transform helpers,
no hooks.603 bypass,436 zero-angle,3057 active cases. Includes nonzero single
axes, both player flag branches and clamps. ASan integration connects actor
follow -> residual orbit -> motion -> view. All8 host tests pass; PS4 static
archive builds. No playable executable/PKG or physical PS4 gameplay proof.

Remaining common tail4bfbdd first optionally moves actorY by debug keys +/-69,
then publishes actor position to715f10/14/18. If signed actor17e>=0, attached230
matches current player and header14->0d==2, it sets desired camera angle=-512
and other desired pair values0. Calls445000 for nonnegative actor17e: selects
player715398/5ce2cc with old selected header104 bit10 gate and clears header180
bit2 along new attached230 chain (sets it on old chain when gate fails).
This actor selection/flag mutation is NOT implemented by the orbit primitive;
world ownership/link validation needed before declaring full source update.
Next connect source selection and remaining tail to world actor registry and
owned camera, then frame lifecycle/particle29. Do not replace caller-selected
mode with an assumed ordinary branch.


### Owned player selection and attached-chain flags

Added MessiahWorldPlayer with owned player715398 and selected5ce2cc handles,
initially absent, read-only accessor and messiah_world_player_select. Reproduces
445000: when old selected exists and its immutable header104 lacks bit10,
set header180 bit2 along its attached230 chain; always publish requested actor
and clear bit2 along requested chain. The old-header condition does NOT veto
the requested selection. Old-chain writes precede new-chain writes, including
shared nodes and selection of the same actor. All native actors have a header;
original null-header old actor branch is not representable by native spawn.
Uses existing actor.header_class and core.header_flags, not new copied flags.

Both traversals are validated before any mutation; shared node budget spans
old and new chains, missing handles/cycles fail atomically. Old chain is not
validated or touched when its header bit10 bypasses it. Native remove clears
matching owned player/selected handles; original actor teardown still separate.
This is a selection service, not possession or automatic camera/frame wiring.

Host integration uses three actually spawned registry actors. Checks initial
absence, budget rollback, old/new overlapping chains, preserved unrelated bits,
invalid/cyclic links, skipped old-chain validation under bit10, same-actor
selection, removal and stale-handle rejection. All8 ASan/UBSan tests pass;
PS4 static archive builds. No new executable-oracle parity claim for this API.

Next complete camera4bfbdd tail: signed actor17e eligibility is not yet a named
owned runtime field (trace constructor/updates before mapping), actorY debug
movement, published715f10 position and attached/header0d==2 property override.
Then wire world-owned camera source/update lifecycle and particle29. No playable
PS4 executable/PKG or physical gameplay proof.


### Camera source finish connected to owned player selection

Traced constructor4452cc..4452d7: signed actor17e starts from descriptor+6 ID,
but original later negates/changes it (e.g.449968/44998f,441ab6). Added separate
MessiahActorInstance.runtime_id, initialized by native constructor. Fixed
query45 VActor to read this mutable field instead of immutable definition ID.
Updated shared ctypes Instance and randomized query oracle to vary runtime ID
independently.15360 comparisons across15 original44e1f0 queries pass, plus1024
original previous-action reads. Native test proves runtime mutation leaves
resource definition ID unchanged. Sign-changing lifecycle routines themselves
are not newly implemented here.

messiah_world_camera_source_finish now implements4bfbdd..4bfc81 over live actors:
optional debug up/down changes current positionY by69 each (separate stores),
publishes current position to owned player.camera_actor_position with validity,
then signed runtime ID>=0 selects actor via445000 service. Before selection,
if attached_next equals previous player and header0d(ai_category)==2, sets only
desired pairs to distance0,angle-512,targetdistance0,targetangle0. Current pairs
remain unchanged. Negative IDs still move/publish position but skip selection
and pair override. Matches zero/zero attached/player equality as original.

Position/properties are staged until player chain validation succeeds; budget
failure leaves everything unchanged. Caller owns disjoint camera properties.
Player select now preserves published position instead of replacing whole
player structure. Removal clears handles only, retains last published snapshot.
Host tests cover actual spawned actors, late selection budget rollback, debug
position publication, linked player override/current pair preservation and
negative-ID no-selection. All8 ASan/UBSan tests pass; PS4 static archive builds.
No whole4bfad0 oracle claim or complete camera source mode selector yet.

Next wire actor-follow/orbit/source-finish into owned camera source updates,
with explicit special-mode selection/overrides rather than assuming ordinary
branch. Shared collision carry and frame lifecycle/particle29 remain pending.
No playable PS4 executable/PKG or physical console gameplay proof.


### World-owned camera source sequence

Added MessiahWorldCamera (update state, residual orbit, Euler angles), explicit
snapshot restore/read-only view, and messiah_world_camera_source. Camera is
unknown until restored; no original defaults are invented. Ordinary negative
mode now consumes live actor current position, orientation and body_radius19c,
current camera properties; stages follow target/reference/clearance, residual
orbit using OLD player flags, then source finish/player selection. Commits owned
camera only after finish succeeds. Late chain errors preserve camera, actor,
player and publication state together. Debug displacement occurs after source
calculation, matching original; it does not retroactively move desired targets.

Negative mode7fddb4 alternative_bypass or7fdd84 hold_source skips follow. Hold
still permits residual orbit; alternative_bypass suppresses it. Both run finish.
Nonnegative mode,7fddb8 fixed_smoothing and7fddb0 special mode return-4 before
mutation. Enabled716070 linked lookup with actor188 bit200 also returns-4:
its alternate actor search remains unimplemented, not assumed absent. Missing
old player is rejected only when nonzero active orbit needs its flags.
Controls snapshot carries actual gates and7fdde4 response explicitly.

Host spawned-actor integration verifies unknown/restore state, late budget
rollback, unsupported mode/linked lookup, normal target/reference/clearance,
source-before-debug ordering and held source retaining its prior targets.
All8 ASan/UBSan tests pass; PS4 static archive builds. No full4bfad0 oracle
or full frame-loop claim. Still no playable executable/PKG or PS4 gameplay.

Next connect owned camera collision/motion step to shared world collision carry
(scale5b1968 must also be retained across actor queries), wire script camera
services to this ownership and implement remaining source modes/overrides.
Particle29 and frame lifecycle/render integration remain pending.


### Owned camera motion shares actor collision carry

Added messiah_world_camera_advance: seeds the composed scene-camera step from
world collision carry, uses owned camera update and actual selected player's
core flags/presence, and commits update/carry/flags/snap together on success.
Caller actor-presence/flag snapshots are ignored. Source selection remains a
separate explicit stage; pre-collision overrides must already be supplied.
View/projection, input freeze state and frame scheduler are not implied.

World carry now retains scale5b1968 in addition to fraction/normal/marker/start/
contacts. Every existing actor query publishing carry now publishes scale too.
Camera seeds start/contacts explicitly so a skipped query preserves all shared
fields, including prior actor scale for motion thresholds. Query failures leave
camera/carry/outputs untouched; traversal workspace remains expendable.

Integration tests: actual spawned actor ground ray -> no-query camera smoothing
uses that ray's scale and yields position5 (divisor13), preserves all carry;
next actor zero-length sweep retains fraction. Live selected actor flags override
caller flags and produce divisor13. Actual3DX floor camera sphere hits/publishes
positive scale/contact count; subsequent bypass no-query step preserves carry;
late scene budget error rolls back camera/carry/output flags/snap. All8 host
ASan/UBSan tests pass. PS4 static archive builds.

Next wire world script camera setters to owned state, implement source special
modes/overrides, and advance frame lifecycle/particle29/render path. Source and
advance remain separately atomic stages, not an atomic whole frame. No playable
PS4 executable/PKG or physical console gameplay proof.


### Script camera commands use world ownership

World camera snapshot now owns MessiahCameraControls (interpolate4f89d8,
override_enabled7fdd80, override_distance7fdb18). Added world pair/clearance
setters requiring restored camera. World script15/16/38 callbacks default to
these services; explicitly supplied external callbacks retain precedence.
No ScriptCalls ABI change. Earlier successful commands remain applied when a
later command fails, matching existing VM semantics.

Owned camera_advance reads interpolation from owned script_controls; caller
motion.interpolate is now ignored alongside caller actor presence/flags. This
keeps type15/16 current-pair writes and motion smoothing on one control value.
Other source/motion globals remain explicit snapshots as documented previously.

Spawned-actor VM tests execute actual encoded commands from three actors into
one camera, verify unknown-camera failure, current-pair writes when interpolation
off, desired-only updates when on, override-distance writes, shared clearance,
and script-produced current distance feeding source targets. External clearance
callback leaves owned camera untouched; default callback updates it. Motion
test intentionally passes interpolate0 while owned value1 and still smooths.
Updated old missing-callback expectation for now-supported owned fallback.
All8 ASan/UBSan host tests pass; PS4 static archive builds.

Next implement remaining special source modes/overrides and connect frame
lifecycle/particle29/render path. No full game frame, playable executable/PKG,
or physical PS4 gameplay proof yet.


### Linked actor camera source branch

Implemented4c07fb..4c0881 via messiah_camera_actor_linked: desired position is
point(-400,500,-500) transformed by selected actor78 affine matrix (translation
included); desired target is main actor18 with Y+200. Previous reference34 and
clearance1c4, including clearance validity, are preserved. This differs from
ordinary follow and must not zero/rebuild those fields.

World source linked lookup now accepts an explicit known ordered270-list
snapshot of actor handles and resolved160->2c->20 target handles. Zero target
means missing AI/group/target. No inference from registry order. First matching
target ends search BEFORE type test; type48 selects linked branch, any other
type falls back to ordinary follow even if a later matching type48 exists.
Snapshot unknown still returns-4. Only traversed prefix is validated/budgeted;
budget also covers later player selection. Supported under original716070 and
actor188bit200 gate, with normal hold/bypass precedence retained. Registry
lifecycle still needs to supply actual list/group membership automatically.

Extended check_camera_follow.py executes real original linked block +467080
without hooks:4096 linked cases match all40 result bytes, with unrelated camera
bytes preserved;4096 ordinary cases also pass. Host spawned-world tests verify
linked affine result, targetY+200, preserved reference/clearance, late budget
rollback and first-wrong-type fallback. All8 ASan/UBSan tests pass; PS4 static
archive builds. No whole-original-source/frame oracle claim.

Remaining camera modes: nonnegative/fixed source,7fddb8 and7fddb0 paths and
pre-collision overrides. Frame lifecycle, particle29 and rendering remain
incomplete. No playable PS4 executable/PKG or physical console gameplay proof.


### Nonnegative fixed camera source

Added messiah_camera_fixed_source for4bfafc..4bfbaa. Actual source9c affine
matrix transforms global7fddbc offset into both reference34 and desired4c;
offset with float-stored Z+500 transforms into desired target70. Clearance0.
Extended follow oracle runs original block with real467080, no hooks:4096
fixed results match all40 output bytes; existing4096 ordinary and4096 linked
cases continue to pass. This is target math parity, not entire source parity.

WorldCamera snapshot now includes previous view, dimensions, projection and
world planes with explicit known flags. Nonnegative mode accepts explicit
resolved fixed source matrix/offset and selected4f89c0[mode] angle; no inferred
source or unchecked table indexing. Unknown previous view rejects. Source
computes targets,420ed0 projection then481250 planes using PREVIOUS view and
CURRENT motion.position, before orbit and source-finish. Projection angle_y
retains selected angle (original4f74e0). Local-plane scratch not represented.
Nonnegative mode without fixed source remains-4. Negative7fddb8/7fddb0 modes
remain unsupported; in fixed mode those flags correctly bypass residual orbit
rather than preventing fixed source selection.

Host integration verifies missing-view rollback, affine position/target,
clearance0, projection availability, unchanged current position and fifth plane
offset from currentZ33, not desiredZ3. All8 ASan/UBSan host tests pass; PS4 static
archive builds. Host still supplies real source state and dimensions; no
render-loop view recomputation or implicit complete frame introduced.

Remaining source paths: nonnegative no-fixed-source4bfe5b, negative7fddb8 and
7fddb0. Then pre-collision overrides and frame lifecycle/particle29/rendering.
No playable PS4 executable/PKG or physical console gameplay proof.


### Nonnegative camera without fixed source

Added messiah_camera_detached_source: Euler94 uses4096 units/revolution;
717c70 yaw is already radians (420b80). Compose Euler * Y rotation with reverse
sum order, transform(0,0,-100), normalize420040, store scaled100 offset. Desired
angle1b0 is float(attachedY-currentActorY). Reference copies actor48 (native
positions[4]); target adds rotated offset, Y additionally uses angle, then
position subtracts offset from STORED target. Do not simplify the roundtrip to
reference, since float cancellation differs. Clearance0. Finite math policy,
x87 sine/cosine onx86 with double sine spill; portable trig fallback unverified.
Original preliminary transform(0,0,1) is overwritten and omitted natively.

New check_camera_detached.py executes4bfe5b..4c004f with real projection/math
helpers and no hooks.4096 cases compare all40 target bytes and desired angle
exactly, with empty or single type81 attachment. This oracle compares target
math, not the original plane/projection side effects or general list traversal.

World source accepts explicit known detached_yaw and selected mode angle when
mode>=0 and fixed_source absent. Searches live attached230 chain for first
core.type81, fallback actor itself; validates visited handles and rejects cycles
or budget exhaustion. Uses existing actor positions[4] for48, positions[0] for18.
Projection/planes still use previous known view/current camera position before
orbit/finish. Desired distance and current pairs unchanged; only desired angle
is assigned (does not mark an otherwise unknown distance/angle pair valid).

Spawned-world test verifies cyclic-chain rollback, attached height delta,
reference48 instead of current18, target direction and clearance0. All8 host
ASan/UBSan tests pass; PS4 static archive builds. Remaining source paths are
negative7fddb8 and7fddb0, plus pre-collision overrides and full frame lifecycle,
particle29 and renderer. No playable PS4 executable/PKG or physical gameplay.


### Prepared camera path sampling4783a0

Added MessiahCameraKey (48 bytes: signed time, ease_out, ease_in, position,
incoming tangent,outgoing tangent) and messiah_camera_path_sample. This is a
prepared runtime key array, not raw SCN/3DX loading or tangent generation.
Select first interval start<=time<end; when none matches, return LAST key,
even before the first timestamp. Exact key time copies position. Count1 ignores
time entirely; count0 rejects natively instead of dereferencing nonexistent key.

For a segment, float-store time fraction after original signed32 wrapped time
difference, apply4781c0 ease (normalize ease pair if sum>1), float-store result,
compute/store478280 Hermite weights then4782e0 ordered tangent/position sums.
Finite used math policy, atomic output and input alias supported. Native helper
omits unused original diagnostics and does not advance camera time.

New tools/check_camera_path.py executes complete original4783a0 and all ease/
Hermite helpers, no hooks:4096 exact12-byte outputs,1..8 keys, zero and nonzero
normalized eases, endpoint/interior/before-first/after-last cases, alias/errors.
Native tests cover midpoint, exact endpoints, before-first-last behavior and
single-key ignored NaN time versus multi-key rejection. All8 ASan/UBSan host
tests pass; PS4 static archive builds.

Next timeline4c0648: absent7fdd7c clears7fddb0 and jumps to common tail. If
7fdd4c>7fdd58, clear active; when flags7fdd5c bit2 is absent first restore
current40/64 from saved7fdd60..74, BUT still evaluate desired tracks that call.
Record counts+10/+30 zero mean static vectors+24/+44, otherwise key pointers
+14/+34 sample4783a0. Flagbit1 copies desired to current (even after restore).
Original4248f0 diagnostic then increments time7fdd4c by7fdd48 and stores OLD
time to7fdd50. Speedcamera1a0 is only printed here, not used as time increment.
Reference and clearance unchanged. Need ownership, original-vs-native timeline
oracle and world source integration. Negative7fddb8 path also remains. No
playable PS4 executable/PKG, complete frame or physical gameplay proof.


### Timed special camera lifecycle and world integration

Implemented messiah_camera_timeline_step for4c0648..4c0771: inactive no-op;
missing track record clears active only. Present tracks use fixed vectors when
count0, otherwise prepared4783a0 keys. Strict time>end clears active and restores
saved current position/target unless flags bit2. STILL evaluates desired tracks
that call; flags bit1 copies desired to current even after restoring. Stores
old time to previous then float(time+step). No clamping or camera-speed-derived
step. Reference/clearance untouched. Only diagnostic4248f0 omitted. Finite used
math policy; stage all mutable outputs until success.

WorldCamera owns timeline values/known state; prepared track arrays are borrowed
for the source call, not retained pointers. Known timeline active/flags override
caller special-mode snapshots in source and camera_advance. Expiry or missing
record therefore affects residual orbit immediately and subsequent collision/
motion mode selection. Source doesn't fall through to ordinary follow on the
same call that clears special mode. Unknown active special state returns-4;
negative7fddb8 still takes precedence and remains unsupported.

New check_camera_timeline.py executes4096 original branch cases, stubbing ONLY
4248f0 diagnostic. Real4783a0 sampling/helpers. Current/desired vectors, time,
previous time and active flag match exactly for static/keyed/mixed tracks,
absent record, all four flag combinations, expiry and time==end. Native world
tests verify end boundary, restore despite continued desired/time evaluation,
snap overriding restore, owned inactive beating stale caller flag, and rollback
on missing key storage. All8 host ASan/UBSan tests pass; PS4 static archive builds.

Prepared track parsing/tangent construction and original sequence activation
still need wiring. Remaining negative7fddb8 source, pre-collision overrides,
frame lifecycle, particle29 and rendering remain. No playable executable/PKG
or physical PS4 gameplay proof.


### Camera timeline activation values after record selection

Added messiah_camera_timeline_begin + owned world wrapper for45d97a..45da5f.
Caller supplies actual record position start/end18/1c and target start/end38/3c,
and explicit MAIN camera snapshot4fd7ec/4fd810 (not assumed same as current
owned camera). Start=min(starts) using original strict comparisons, end=max(ends),
time/previous=start, step1,flags0,active1,saved=main. Does not derive bounds from
key counts or enforce start<=end. Finite used inputs; atomic result. World
requires restored camera and marks timeline known only after success.

New check_camera_begin.py executes original block without hooks, constructing
actor->scene->model->6c record path and main-camera globals.4096 cases match
all48 represented timeline bytes exactly, both range orderings and signed zero.
Original scene7fdd78 and record7fdd7c writes checked, but native wrapper does NOT
yet own corresponding scene/track registry handles. Global start7fdd54 is reflected
in initial time/previous, not retained as an extra later-query field.
Host test now runs actual begin -> source at end boundary -> expiry restore,
proving initial flags/step are replaced and saved main camera is distinct from
current camera. All8 ASan/UBSan tests pass; PS4 static archive builds.

Activation command before45d97a: scene model camera sequences at6c, count1c,
80-byte records; commandflags byte1&88 triggers name search using op+0c via
4e6f10, on match caches ordinal op+4 and clears88/frees name. When mode4f89d0
>=0 it calls449c70(actor,-1,0) before activation. These name/cache/mode side
effects and actual sequence loading/tangents remain unimplemented. Existing
3DX camera point parser is DIFFERENT header1a/16-byte point list, not this
header1c/80-byte sequence list. Do not reuse point array as tracks.
450bd0 has timeline flags ops for first arg1: mode8 assign,24 OR,26 clear,23 AND.
No new VM dispatch/flags handler claimed this turn.

Next resolve sequence loader and command dispatch/449c70 transition so real
scene scripts can call activation. Remaining7fddb8 source, frame lifecycle,
particle29/rendering still pending. No playable executable/PKG or PS4 gameplay.


### Real 3DX camera sequence loading

Implemented messiah_3dx_camera_sequences following original41d380: header1c
counts 80-byte sequence records, header1e counts the following 48-byte prepared
keys. Locate these after trigger auxiliaries, count18 records and count1a camera
points. Serialized key pointers are presence markers; rebase position/target
runs in record order into caller-owned key storage. Preserve raw16-byte names,
position/target bounds, static vectors and prepared key fields. No allocation
or tangent reconstruction. Outputs remain unchanged on invalid/truncated input,
insufficient capacity or traversal budget; positive count with absent marker or
aggregate key runs beyond pool are rejected. Unused pool keys are accepted.

Extended check_3dx_triggers.py executes complete original41d380 with only the
existing bounded file-read hook. All319 local files match:86 sequences and1554
prepared keys, including read spans, bounds, vectors, key bytes and pointer
rebasing.672 samples from these actual keyed tracks match original4783a0 exactly
at before-start, start, midpoint and end. This supersedes earlier notes about
pending tangent construction: these files already contain prepared tangents.

Synthetic native tests cover pooled track rebasing, direct interpolation,
truncated keys, invalid counts/markers, insufficient budget and atomic failure.
All8 host ASan/UBSan tests pass; PS4 static archive builds. This is not a PS4
executable, package, rendered scene or physical-console gameplay test.

Next: owned scene sequence registry and script activation/name-cache/mode
transition. Inspection of45d850..45d97a shows a failed name search still reaches
activation if model exists, retaining op+4; do not invent an early return without
checking the command producer. Negative7fddb8 source, frame lifecycle,
particle29 and rendering remain unfinished. Original assets remain local.


### Camera timeline flags and signed playback step

Implemented complete450bd0 as messiah_camera_timeline_control, plus world-owned
wrapper requiring a known timeline. Selector1: mode8 assigns flags,24 ORs,26
clears selected bits,23 ANDs; unknown modes no-op. Selector2 uses signed mode
(not value) times exact original float constant0x1.0624dep-10, stored as float
step. Negative/zero step is allowed. Other selectors no-op. No unrelated timeline
fields changed and no active-state gate. World wrapper needs known state rather
than inventing initial globals; primitive itself has no such gate.

check_camera_control.py executes the COMPLETE original450bd0 with no hooks:
4096 cases match all48 timeline bytes, including arbitrary prior bytes, all flag
operations, signed speed extremes and unknown selectors/modes. Host world test
now changes flags and sets2000 -> step2, then runs boundary and expiry/restore
with time10 ->12 ->14. All8 ASan/UBSan tests pass; PS4 static archive builds.

VM caller45499a: selector is signed op+8, mode comes from44d990 scalar(selector2,
signed op+10, flags byte1) then original double-to-integer conversion; value is
signed op+2. VM dispatch not connected yet. Activation mode transition449c70
calls493a90: importantly, positive current mode decrements once; it does NOT
unconditionally set mode=-1. Mode0 also resets camera fields94/98/9c and copies
717c6c->1b0,717c68->1c4 before decrement. Player/hold/special/audio gates still
need faithful integration. Do not replace this with a guessed mode assignment.

Next remains scene-owned sequences/name selection, activation and VM dispatch,
then remaining camera source/frame/particle/render work. No playable PS4
executable/PKG or physical-console proof. Original files remain local.


### Call94 reaches owned camera timeline

Resolved Call94 by original call table80aae0 +94*4 ->4548f0. Added atomic
messiah_script_camera_timeline_decode: raw signed word8 selector, raw signed
word2 value sign-extended to32 bits; signed word10 resolved with scalar selector2
then the existing exact SHLD/masked-shift integer conversion. Native VM dispatch
requires the appended ScriptCalls.camera_timeline service. World bridge defaults
to owned timeline control; explicit external callback takes precedence. Unknown
owned timeline still errors instead of inventing initialization. Updated ctypes
ScriptCalls layout in check_callsub.py.

check_camera_control.py now also runs4096 complete original4548f0..45ea56
cases with real44d990 resolution and450bd0, no hooks: immediate/local/global
integer/float operands, signed selectors/value, flag modes, out-of-range integer
conversion and exact whole timeline state. Prior4096 direct handler cases also
pass. CallSub ABI regression passes31 original comparisons.

Native VM tests exercise speed and flags, missing service failure and malformed
length preserving decoded outputs. World sequence test now sets step2 through
an actual Call94 script then observes time10 ->12 ->14 and expiry restore.
All8 ASan/UBSan tests pass; PS4 static archive builds. No playable executable,
PKG, frame scheduler or physical-console gameplay proof.

Remaining camera activation requires scene-owned sequence storage and the
original name lookup/cache/mode transition. Script control now connects to the
same owned timeline used by source and advance, but does not choose a sequence.
Original data stay local. Continue activation before claiming scene playback.


### Type60 camera sequence name selection

Original operation table80aedc+60*4 resolves45d850. Added bounded
messiah_camera_sequence_select using prepared3DX sequence arrays. In the default
C locale original4e6f10 folds ASCII uppercase; bytes above127 stay unchanged.
First match wins (including duplicate/empty names). No match retains caller's
existing ordinal; NULL name models cached-index path. Native validates selected
ordinal, NUL-terminated query within supplied span and visited record names
within16 bytes; outputs atomic on invalid input/budget exhaustion. Unsupported
locale-dependent comparison and original malformed out-of-range reads are not
emulated. No script cache mutation/free or scene/mode side effects here.

New check_camera_selection.py executes4096 original45d850..45d942 cases with
real4e6f10 and only free replaced by RET, checking ordinal and whether original
cleared name flags. Covers cached path, all8/80/88 name flags, missing names,
duplicates, empty/case/high-byte names. All pass. Native synthetic3DX test now
loads -> selects SCENE -> begins -> samples time5, obtaining position50,target99;
also tests missing-name fallback, bounds/budget and unterminated query rollback.

Next own sequence/key storage with scene lifecycle, connect type60's cache and
mode transition. Important activation detail from45d9f4: record is selected from
CALLER actor scene, but global7fdd78 receives current PLAYER actor scene. Do not
assume these actors/scenes identical in world integration. Existing main-camera
snapshot and original mode transitions must remain explicit.

No playable executable/PKG or physical-console gameplay. Original data local.


### World-owned scene camera sequence storage and playback binding

Added immutable camera resources keyed by nonzero scene token. Loader copies
all decoded sequence/key data from3DX into world-owned allocations; aggregate
registry memory is explicitly capped, duplicate tokens rejected, failed parsing
or allocation leaves registry unchanged. World teardown frees every allocation.
No scene unload/replacement API yet: registry lifetime currently equals world.
This ownership boundary does not retain original file buffers.

messiah_world_camera_sequence_begin selects from caller actor's registered scene,
requires a live selected player and restored camera, stores player.scene separately
from the record's scene, applies verified timeline_begin with explicit MAIN camera
snapshot and binds selected owned tracks. Selection/begin failures preserve camera,
binding and caller outputs. Source uses bound tracks ahead of caller's borrowed
tracks. Expiry retains binding; camera_restore and raw timeline_begin detach it,
so external snapshots cannot accidentally reuse an old selection. Binding accessor
exposes record scene/player scene/ordinal without exposing storage pointers.

This API is explicitly AFTER original449c70 mode transition, which remains caller
work. It does not implement type60 VM dispatch or mutate/cache its name operand.
No inferred scene population, camera defaults or frame scheduler.

World integration test now loads a two-key3DX sequence, overwrites ALL source
bytes, uses caller.scene701/player.scene702, selects INTRO case-insensitively,
checks failed reselection atomicity and then runs source WITHOUT borrowed tracks.
Call94 sets step2 and owned playback yields expected position/target, advances
10 ->12 ->14 and restores saved main-camera state on expiry. Restore detaches
binding and existing invalid borrowed-key rollback test still passes. Memory
limit/duplicate-token paths also covered. All8 host ASan/UBSan tests pass and
PS4 static archive builds. No playable executable/PKG or physical-console proof.

Next integrate type60 cache and mode transition with this ownership, then continue
remaining source/frame/particle/render work. Original assets remain local.


### Original previous-camera mode transition for type60

Added messiah_camera_mode_previous for COMPLETE449c70(actor,-1,request) path
including real493a90 effects. Explicit state: mode4f89d0, request715f0c,
selection4f74ec, opaque fixed-source identity7fddc8, camera Euler94/98/9c,
desired-angle1b0 and still-unnamed field1c4. Controls supply four gates7fddb8,
7fdd84,7fddb0,7fddb4, gate5d25e0, player presence/category18d, audio availability,
and saved717c6c/717c68 floats. No defaults or host-pointer casts.

Always publishes requested third argument; negative final mode forces request=-1.
Four main gates prevent decrement. gate5d25e0 permits it only for positive mode;
otherwise nonnegative mode plus live player decrements once. Mode0 first zeroes
Euler, sets selection=-1 and copies both saved floats, then reaches-1 and clears
fixed source. Positive1 reaches0 without resetting camera. A decrement requests
sound6 iff player category is not8 and audio is available (including0 ->-1).
Returns sound request explicitly; actual audio sink remains a later service.
Type60 calls this only if pre-transition mode>=0; it must use OLD timeline active
state before activating the new timeline. Other449c70 requested modes excluded.

check_camera_mode.py executes4096 full original449c70 -1 paths with actual493a90,
hooking ONLY audio48a630. All36 represented state bytes match, including raw
prior float payloads and every gate;270 audio calls match exact arguments
(6,0,0,100,0,0,0,0). Host tests cover1 ->0 ->-1, reset/copy and blocked/error
behavior. All8 ASan/UBSan tests pass; PS4 static archive builds.

Next compose this transition with owned sequence activation and type60 script
cache, preserving explicit audio service and main-camera snapshot. Primitive is
not yet world/VM-wired. No playable executable/PKG or physical-console proof.


### Composed camera activation and explicit type60 VM service

Added world_camera_sequence_activate: prepares previous-mode transition only
when input mode>=0, using LIVE selected-player type and OLD owned timeline
active (if known), then selects/binds scene sequence and begins its timeline.
On successful0 ->-1 transition, owned Euler/desired angle are reset/copied too.
Mode snapshot and sound6 request are explicit in/out values for caller's source/
advance/audio services; field1c4 remains in that snapshot. Mode<=-1 skips the
transition entirely, preserving request as original type60 does. Unknown scene,
invalid selection or main snapshot leaves world/binding/mode/sound unchanged.
This native atomic error boundary intentionally does not emulate invalid reads.

Added immutable serialized type60 decoder: index+4, optional inline NUL name
when flags88 and length+12 match payload. Single8/80 flags require prepared
runtime pointer storage in original and are rejected by this serialized decoder.
Appended ScriptCalls.camera_sequence and VM dispatch; world bridge forwards an
explicit external service. It deliberately errors when service is absent: there
is no invented main-camera/mode/audio context or automatic cache. Updated ctypes
CallSub ABI layout,31 original regression cases pass.

World integration test now runs a named type60 SCRIPT via that explicit service,
through decoder -> mode0 reset -> owned sequence begin, then Call94 step2 and
subsequent source playback/expiry. Uses overwritten input3DX bytes, distinct
caller/player scenes, and immutable CMP bytes. Second activation verifies OLD
active timeline blocks decrement despite stale controls.special=0. Invalid index
preserves mode/sound/world; missing VM service preserves camera. Decoder rejects
unterminated names/prepared-only flags and accepts cached32-byte index form.
All8 host ASan/UBSan tests pass; PS4 static archive builds.

Remaining: persistent per-command index/name cache and normal host service
context (main camera, mode, audio), not only test adapter. Cache cannot be keyed
only by actor or stored by mutating original borrowed CMP. Actual frame/scene
scheduler and renderer remain unfinished. No playable executable/PKG or
physical-console gameplay proof. Original data remain local.


### Persistent world-owned type60 command cache

Added camera_command_load/run/state. Stable nonzero command token is supplied
by program owner; it is NOT actor identity or a raw borrowed pointer. Loader
copies decoded name/index, enforces aggregate command memory limit and bounded
registry lookup, rejects duplicate tokens atomically. Command records share
world lifetime and are freed at teardown. Run resolves the cached name/index
through composed activation. Successful NAME MATCH replaces ordinal and frees
name (subtracts bytes from accounting). Missing names with valid fallback ordinal
retain name, including after successful activation. Failed activation retains
all cache fields and mode/sound/world state. Cached ordinal is shared across
actors/scenes using the same command token, matching original command mutation.

World VM test adapter now calls production cached command_run. Tests cover
first named type60 activation, released-name cached state, original CMP unchanged,
zero traversal budget, allocation cap, duplicate token, copied pending name after
input overwrite, failed invalid-index activation and successful missing-name
fallback retaining name. Reusing token53 with a second actor/scene whose INTRO
is at index1 correctly uses cached index0, then switching back preserves normal
playback. This verifies why cache cannot be keyed per actor or re-resolved per
scene. World teardown under ASan/UBSan checks resource cleanup.

Native all8 tests pass; PS4 static archive builds. Original assets stay local.
Remaining host integration must assign stable command tokens from owned program
identity/operation offset and provide main-camera/mode/audio context. The test
adapter maps its single command to53; no automatic mapping or complete frame
loop is claimed. Registry unload/replacement remains unimplemented (world lifetime).
No playable executable/PKG or physical PS4 gameplay proof.


### Camera command registration from loaded CMP programs

Added stable token derivation resource32<<32 | operation_offset32. Resource must
be nonzero and unique for world lifetime; ALL programs/subroutines in one CMP
share its resource identity, rather than using actor IDs or program ordinals.
world_camera_program_load registers every type60 operation from a validated
MessiahCmpProgram using actual serialized spans. Shared traversal budget charges
operations and cache lookup entries; aggregate command memory limit enforced.
Duplicates, invalid spans, allocation or budget failure roll back entire batch,
including all newly allocated names and memory accounting, preserving existing
cached commands. No raw original buffer pointers retained.

World VM test adapter now derives token from supplied CMP resource and operation
offset; fixed token53 removed. Program loader registers the command automatically.
Existing name/activation/playback/cross-actor cache tests pass. Additional tests
exercise invalid resource ID, token value, duplicate batch, invalid second span
and budget exhaustion AFTER first command was allocated; no partial cache survives.

New check_camera_programs.py scans actual Messiah.cmp using independent Python
reader, loads each relevant native program, registers and checks every operation
identity, original index and pending-name state. PASS:21 programs,72 commands,
all72 named. This is real-data integration evidence, not original executable
execution or activation of those real commands. All8 ASan/UBSan tests pass;
PS4 static archive builds. Original files remain local.

Next normal world-script service/context must consume this resource+offset mapping
and supply live main camera/mode/audio; current end-to-end test still provides an
explicit adapter. Full scene/frame scheduler, remaining sources/particles/render
remain incomplete. No playable executable/PKG or physical-console gameplay proof.


### Default world-script type60 service (test adapter removed)

Added messiah_world_actor_run_script_camera with explicit per-run
MessiahWorldCameraScript context: CMP resource ID, MAIN camera snapshot pointer,
mutable mode state, controls, per-camera-command traversal budget and sound6 sink.
It derives resource+serialized-operation-offset tokens from the actual VM operand,
executes production owned command cache/activation and sends any verified sound6
request to the supplied sink. Existing run_script delegates with NULL camera,
preserving its behavior and ABI. Explicit external camera_sequence overrides the
default just like other world services. No ScriptCalls layout change this turn.

Context pointers are borrowed only for run. Host must use updated mode for later
source/advance calls; no implicit mode defaults. audio_available requires a sound
sink (contract checked before mutation); sink is void and must not mutate world.
This supplies the exact sound6/volume100 event, not platform audio playback.
Missing resource/cache/context returns failure. Script failure preserves earlier
successful commands, consistent with existing VM semantics. Operation-address
range is checked against the current CMP buffer before deriving offset.

Removed custom CameraActivationTest bridge. The integration test now calls the
normal world runner with camera context, covering registered named type60 ->
mode0 reset -> owned sequence playback -> Call94 speed -> expiry restore. Same
program executes for second actor/scene with cached ordinal through this default
service and returns to first scene. Sound delivered once, not again on cached
negative-mode activation. Missing service/audio/resource and explicit external
override are tested without camera mutation. All8 host ASan/UBSan tests pass;
PS4 static archive builds. Original CMP stays unchanged.

Host still needs to populate/update main camera, mode/controls and the actual
audio sink as part of its frame loop. Camera sequence VM/ownership integration
is now available without a bespoke test adapter. Remaining negative7fddb8 source,
pre-collision overrides, scene/frame lifecycle, particle29 and rendering prevent
playability. No executable/PKG or physical-console gameplay proof.


### Negative locked camera source: ordinary orientation branch

Implemented messiah_camera_locked_source for4c045c..4c063d (negative mode,
7fddb8 set, current player header160 bit400000 CLEAR, after optional alignment).
Uses actor18 as reference, desired angle10, local(0,0,-100) rotated by camera
Euler and717c70 yaw then normalized/scaled100. Desired target adds actor position
and10Y; desired position subtracts stored offset from stored target, preserving
cancellation rounding. Clearance0. Math exactly shares detached_source with
explicit angle10; no additional rotation implementation. Diagnostic4248f0 omitted.

World source supports this branch with explicit MessiahWorldLockedCamera snapshot
(player header160 flags,7fddac alignment flag,yaw). Requires live selected player.
Locked path takes priority over timeline, even if timeline unknown/special flag1;
orbit bypass/finish remain existing behavior. No projection/planes update in this
negative branch. Unknown snapshot, requested player alignment or terrain branch
still return-4; do not silently substitute ordinary orientation for terrain.

check_camera_locked.py executes4096 original4c045c..4c063d cases with real math
helpers and only diagnostic hook. All512 camera bytes match, covering all40
follow bytes, desired angle and untouched camera data. Native world test verifies
reference/current position rather than previous position, +10Y, zero clearance,
priority over unknown special state and unsupported-branch rollback. All8 host
ASan/UBSan tests pass; PS4 static archive builds.

Remaining locked branches:4c0068..4c00b2 optional7fddac aligns camera Euler from
OLD player's matrix78 via4210c0 (yaw717c70=0; Euler0/2=0; Euler1=stored Yangle*
float651.8986206054688).4c00b2 reads player258 header160; bit400000 triggers up to
two42b0d0 ground queries, frame construction from normal5b1994 or player's matrix,
then4c0385 targets anchored at PLAYER positions48 and angle20. Reference still
CALLER positions48. Need query carry and frame construction before enabling it.
Original data remain local; no playable executable/PKG or physical-console proof.


### Locked camera alignment to actual selected player

Added messiah_camera_align_player for4c0071..4c00b2 including the USED middle
angle of4210c0. Computes signed double-stored sqrt(1-matrix6^2), sign flipped
when matrix0 and8 are both negative; middle=fpatan(matrix6,cosine), rounded to
float BEFORE multiplication by original float651.8986206054688. Singular cases
use the original clamped asin construction. Euler0/2 and717c70 yaw become0.
Only matrix0/6/8 affect this used result; finite policy rejects nonfinite used
inputs atomically. Does not claim a full three-angle matrix decomposition API.

World locked source now reads OLD selected player's live orientation matrix,
not caller actor orientation, when align_player is set. Updates owned Euler and
new source_yaw/source_yaw_known fields atomically with source/finish. Known yaw
supersedes stale fallback snapshots for both locked and nonnegative detached
sources. New world_camera_yaw_set publishes later actual717c70 changes without
clearing active sequence binding; snapshot restore still replaces whole state.
Terrain header160 bit400000 remains unsupported and returns-4.

check_camera_alignment.py executes4096 original alignment blocks with COMPLETE
4210c0 and no hooks. Whole512 camera bytes and yaw global match exactly; includes
signed zero, opposite cosine sign, singular values, near-one and out-of-range
finite matrix6. Native test uses a DIFFERENT selected player's90-degree matrix,
checks Euler1024/yaw0, verifies sticky owned yaw beats stale supplied yaw2, then
explicit yaw update changes targets. Nonfinite yaw setter and terrain-branch
failure preserve state. All8 host ASan/UBSan tests pass; PS4 static archive builds.

Next implement locked terrain branch4c00b2..4c0457 with two possible42b0d0 probes,
normal-derived frame and sticky collision carry. Then remaining pre-collision
source overrides/frame/particle/render work. Original assets remain local; no
playable executable/PKG or physical-console gameplay proof.


### Locked terrain camera source and world orchestration

Added messiah_camera_ground_source for4c00cf..4c0451. First ray uses camera40
with startY+50/endY-50; on zero flags, second ray uses old player's18 with
Y=float(player1b0+playerY), endY=float(startY-100). Flags begin0 and carry to
second call. Callback supplies original post-query normal5b1994. Both miss:
copy player orientation's9 floats and zero translation. Hit: row0=cross(player
row2,normal), row2=cross(normal,row0), NO normalization. Original surprisingly
copies normal.X into ALL three row1 slots; reproduced. Transform(0,0,1) as point,
desired position=PLAYER positions48, desired target=position-10*direction,
reference=CALLER positions48, desired angle20, clearance0. Finite used data and
atomic outputs; external ray side effects remain callback responsibility.

World locked source supports header160 bit400000 via explicit ground_ray/context
and actual player_height (player1b0). Uses live OLD selected player orientation,
current position and previous position, plus caller previous position and owned
camera current position. Optional alignment runs first. Missing service returns-4;
query errors propagate before source_finish, preserving world camera/player.
Actual collision carry/scene resolution still belongs to supplied service.

check_camera_ground.py executes4096 original4c00cf..4c0451 cases with real cross/
transform helpers; ONLY42b0d0 scripted. Exact6826 ray start/end/incoming-flag
records and whole512 camera bytes match: first hit, second hit, both miss,
nonunit/zero normals and distinct caller/player coordinates. This is not real
scene-collision proof. Native world tests exercise second hit and query failure,
verify actor/player reference distinction and untouched camera/player on error.
All8 ASan/UBSan tests pass; PS4 static archive builds.

Next provide real player-scene collision adapter with owned sticky fraction,
normal, response marker, scale/start/contacts and transaction around source_finish.
Then remaining pre-collision overrides/frame/particle/render work. No playable
executable/PKG or physical-console gameplay proof. Original data remain local.


### Terrain camera connected to player-scene collision

Added messiah_world_camera_ground_ray, a transaction-local service running
radius-zero, mode-zero, one-iteration world_move in the selected player scene.
Carries fraction/normal/response marker and last query scale/start/contacts
between probes. Outputs and context are preserved on query errors. Collision
response advances the saved start to one unit before a floor contact; it is
not the incoming ray origin. The new fixture initially assumed otherwise;
corrected its expectation without changing the verified response algorithm.

messiah_world_camera_source_collision resolves the OLD live player's scene
owner, overrides the ground callback locally, and stages owned collision carry
until source math and source_finish/player selection both succeed. Non-terrain
sources delegate without accessing collision inputs. Registry lookup and each
query have a scene budget; actor selection uses its separate actor budget.

Native geometry tests exercise first-probe hit, second-probe hit, both misses,
sticky normal and query-budget rollback against a transformed horizontal floor.
World orchestration tests cover missing owner, failed finish after queries,
unchanged camera/player/carry on error, successful publication of the second
query carry and collision-free ordinary-source delegation. All eight host
ASan/UBSan tests pass; PS4 static library builds. These are host fixture and
cross-compilation checks, not physical PS4 gameplay or an original-executable
comparison of the entire composed world operation.

Next: remaining camera source overrides and frame orchestration, actor/particle
activation, renderer/audio/input integration. Scene collision currently uses
serialized initial poses/materials; dynamic pose/cache integration remains.
No playable executable/PKG exists. Original assets remain local.


### Pre-collision camera position overrides

Implemented original4bec3d..4bec7f precedence in
messiah_camera_position_override: primary7fdda4 uses7fddd8; secondary7fdda8
uses7fddcc and wins when both are active. Diagnostic715350 bypasses both.
Only the winning vector requires finite values; errors preserve destination.
The original copies raw words; finite rejection is an explicit native policy.

MessiahCameraUpdateControls now accepts optional primary_position and
secondary_position snapshots plus diagnostic. world_camera_step applies the
selection to staged desired_position BEFORE sphere/regular collision and
motion. world_camera_advance forwards these controls with owned camera/carry
transaction semantics. NULL snapshots preserve existing callers' behavior.

check_camera_position_override.py compares4096 runs of original4bebcf through
4bec7f, all512 camera bytes including untouched regions. Only diagnostic printf
is hooked; debug4fdb50 is off. Native geometry tests verify secondary precedence
feeds the floor query, invalid selection preserves camera/query/flags/snap,
and diagnostic bypass ignores an invalid active snapshot. All8 ASan/UBSan host
tests pass; PS4 static archive builds. No executable/PKG or console gameplay.

Next concrete camera step: owned secondary lock and post-motion toggle/capture
4befa6..4beff0. The input4fe1e6 is consumed only under debug4fdb50; enabling
captures CURRENT40 position before property smoothing/translation. Debug vertical
motion4bf0ba and absent-scene-registry715324 guard remain outside the composed update.
Full frame scheduling, dynamic actor collision, particles, rendering/audio/input
and playable PS4 integration remain outstanding. Original assets stay local.


### Owned post-motion camera position lock

Implemented complete4befa6..4beff0 in messiah_camera_position_lock_toggle.
Debug4fdb50 off or zero key4fe1e6 leaves state/request untouched. Otherwise
consume key; any enabled7fdda8 disables without changing saved7fddcc position.
Enabling captures current camera40, NOT desired4c, before property smoothing
and translation. Native finite validation applies only to an enabling capture.

CameraUpdate now owns position_lock plus known/consumed markers. Until known,
secondary_position remains the initial snapshot; first accepted toggle adopts
that snapshot and toggles its state. Once known, owned enabled/disabled state
supersedes stale external snapshots. world_camera_step toggles after motion and
before smoothing/translation, staging every change with camera and collision
carry. Successful frames reset toggle_consumed and set it for an accepted
request; input owner clears its request only after successful consumed result.
world_camera_advance naturally persists this state in the owned world camera.

check_camera_lock_toggle.py executes4096 COMPLETE original blocks with no hooks:
512 enables,512 disables,3072 unchanged. Saved position, raw enabled/key bytes,
and all512 untouched camera bytes match. Host world tests cover smoothed current
capture (desired60 -> current10 -> translated12), next-frame reuse, disabling
without stale-snapshot reactivation, pending key under disabled debug gate,
and rollback after a later invalid translation. All8 host ASan/UBSan tests pass;
PS4 static archive builds. No playable executable/PKG or physical-console proof.

Next: inspect absent-scene-registry715324 guard and debug vertical motion4bf0ba; then compose
source/advance/view stages into frame orchestration alongside actor activation,
particles and rendering/audio/input. Input owner still must dispatch and consume
actual events; this milestone supplies camera semantics, not controller input.
Original assets remain local.


### Post-motion view integration and absent-registry correction

Corrected interpretation of715324: it is the allocated scene registry pointer,
NOT a camera collision-enable switch. 480024 reads its count;480042 frees it;
48005c and4802b6 clear it. The zero guard at4bec7f skips directly to4bedff before
copying desired camera4c to local esp38. A snap then copies prior stack38 bytes
into current camera40. check_camera_absent_registry.py runs two no-hook original
cases with identical camera state but different prior scratch vectors, proving
different resulting positions. This is an undefined-input original path, not a
feature to emulate. Native empty-registry behavior remains defined (uses desired
position), and must not be described as exact original absent-registry behavior.
Earlier next-step references to a collision toggle have been corrected.

Added messiah_world_camera_advance_view following original44405e/44406b and
47ac50/47ac58: collision/motion/properties/translation, then420820 view. It uses
explicit camera88 up and FINAL current position/target, publishes view_known,
and preserves source-built planes/projection. Shared implementation retains
existing advance-only API. Camera, collision carry, flags/snap and view commit
only after both stages succeed; a failed view does not consume a pending lock
request or advance motion. Scratch collision workspaces remain expendable.

Host tests exercise interpolated/translated view inputs, unchanged earlier
planes/projection, and invalid-up rollback. Geometry fixture also verifies view
failure after actual floor collision preserves owned camera/carry/outputs,
then successful collision plus view publication. All8 ASan/UBSan tests pass;
PS4 static archive builds. No new whole-original-frame equivalence claim.

Next: connect source plus advance/view to bounded frame orchestration and actual
actor/scene scheduling. Debug vertical motion4bf0ba remains separate. Dynamic
collision poses, particle activation, renderer/audio/input and a playable PS4
executable/PKG remain outstanding. No physical-console gameplay proof; original
assets remain local.


### Transactional camera source/advance/view orchestration

Added messiah_world_camera_frame for original444051 ->44405e ->44406b ordering:
source (including player-scene terrain probes), advance, then view. Shared
mode/fixed_smoothing/special/alternative/debug flags come from the source
snapshot; stale conflicting advance copies are ignored. Advance still takes
interpolation and known timeline state from the world. Terrain uses the real
scene service, never a supplied external callback; config must be mode0 there
(advance itself selects its required query modes).

Frame caller supplies rollback_flags with at least world SLOT CAPACITY uint16
entries, disjoint from world/inputs/outputs. No per-frame allocation. Journals
all actor header flags plus caller current position, player selection, owned
camera and shared carry. Source/finish can select another player, modify old/new
attached-chain flags and debug position; any later motion/view failure restores
all these, including timeline time and pending lock-consumption state. Scratch
is expendable. Capacity shortage returns-2 before mutation; stage errors retain
their original code. Scene/actor budgets remain separate as in component APIs.

Host tests force failure at the final view after source_finish changes player,
chain flags and debug Y; verify complete rollback and untouched result flags.
Then success publishes correct old-position camera target, selected player,
chain flags, motion and view. A scripted camera frame also rolls timeline back
on view failure and advances exactly one time step on retry. All8 ASan/UBSan
host tests pass; PS4 static archive builds. This is component integration tested
with fixtures, not comparison of an entire original game frame.

Next integrate this camera entrypoint with real scene/actor activation and a
bounded host frame driver. Actor simulation, dynamic pose collision, particle
activation, renderer/audio/input and a playable native PS4 executable/PKG remain
unfinished. Debug vertical camera motion4bf0ba remains separate. No physical
console gameplay proof. Original data remain local.


### Real City1/Bob camera frame diagnostic

world_probe now accepts a separate bounded mode after its six resource args:
--camera-probe FRAMES DISTANCE HEIGHT. It loads the real CMP actor/model plus
initial SCN/3DX geometry, selects the first prepared spawn actor, and calls
world_camera_frame repeatedly. FRAMES is1..10000; finite distance/height required.
It allocates reusable collision and rollback scratch once, reports first/last
motion, contact-frame count and a checksum of every computed view matrix.

Explicit DIAGNOSTIC snapshots: prepared geometry only gets enabled=loaded=1 in
the collision registry; original scene load/restore/activation is NOT executed.
Unprepared scenes stay disabled/unloaded. Camera mode=-1, kind0, target pair0/0,
Euler0, up(0,1,0), interpolation1, property speed1; current position starts at
actor position and current target at actor+(0,0,1). Actor remains static; no
animation/script/AI/input tick is implied. Initial flags are printed separately.
First exploratory run retaining initial enabled/loaded0 performed no contacts;
that was not collision verification and prompted the explicit geometry snapshot.

Reproduction (one command line):
```
build/native-host/messiah_world_probe media/extracted/app/pc/city1.scn media/extracted/app/pc/3dxprj media/extracted/app/Messiah.cmp 1439 media/extracted/app/pc/actors/bob/Mod/Test/bob.dcr media/extracted/app/pc/actors/bob/Mod/Test/BOB.000max --camera-probe 120 -600 60
```
Real City1 has118 registry entries, one prepared S1R4 (110 meshes,81 textures,
3427 tree nodes), Bob1439 in scene token56. All120 camera frames succeed and
report contact flags00100000; aggregate view checksumcd20145b repeats exactly.
Final camera(-570.75708,266.710175,5880.41797), target
(-570.75708,225.08728,6310.78271). Local ignored evidence:
artifacts/camera-frames--600-60.log. Five other diagnostic offsets plus the
initial -200/60 run also finish120frames, with no contacts for those placements.
Zero/10001 frame counts and NaN/Inf controls reject with exit2. All8 host
ASan/UBSan tests pass. This change touches only the HOST probe; no new PS4 build
or console validation is claimed. Native PS4 library last built in prior step.

Next integrate actual scene load/restore and actor activation rather than
promoting the diagnostic enabled/loaded snapshot into gameplay initialization.
Then actual script/animation/physics/input scheduling and rendering/audio. No
playable executable/PKG exists and no physical PS4 gameplay is verified.
Original assets and diagnostic logs remain local.


### Scene loader interactive-object registration

Inspection confirms the loader still needs final texture/material binding47ca30,
optional REN postprocess47d080 and scene restore47e860. Empty saved-scene list
returns immediately, but that alone does not complete loading. Spawn enabling
at4810c7 occurs after load and only for the selected valid startup point.
No diagnostic enabled/loaded flags have been promoted to real activation.

Implemented another real final-loader stage: complete41cef0 registration into
128-slot500484/500684 and41ce30 scene removal. MessiahSceneObjectRegistry stores
scene and object tokens, zero object means free. Objects are supplied in actual
runtime linked order; flags&0x1d44 qualify. First free slot wins; when full,
original silently skips remaining objects, preserving their d7 state. Inserted
objects reset d7 to0. Duplicate registrations remain possible as in original.
Per-object/slot budget is explicit; native errors preserve registry, object
states and added count. Scene removal clears matching object AND scene slots.

World owns this registry with register/remove/accessor APIs. world_probe keeps
owned initial object flag/state descriptors beside loaded geometry, and camera
mode registers prepared scenes before running frames. This diagnostic uses
serialized object flags/order; it does not claim later runtime mutations or
original streaming-list construction have been executed. Real City1/S1R4:
110 meshes,23 registered objects in scene56; camera120frames/120contacts and
checksumcd20145b unchanged. Evidence artifacts/world-camera-object-registry.log.

check_scene_object_registry.py executes complete registration/free-slot search
and removal with NO hooks:512 cases,14520 inserted objects. Exact128 object and
scene slots and all original object bytes match, including full table, holes,
nonzero states, varied masks and removal of old/new entries. Native tests cover
budget rollback and skipped-state preservation. All8 ASan/UBSan host tests pass;
PS4 static archive builds. This is registration, not interaction execution.

Next: actual texture/material postprocess and scene lifecycle, then consume the
owned registry in world object interaction4b7100 rather than borrowed candidate
snapshots. Saved-scene restoration, actor activation, full scheduling and
render/audio/input integration remain. No playable executable/PKG or physical
PS4 gameplay proof; original assets stay local.


### Explicit user pause

User requested a pause after4132f3a. Worktree was clean; no active build,
camera probe or registry oracle process remained. Last completed validation:
8 host ASan/UBSan tests pass, PS4 static archive builds; City1 camera diagnostic
120frames/120contacts checksumcd20145b. No playable executable/PKG or physical
PS4 gameplay verification. Original game data remain local.

Read-only investigation since that commit: registry consumer4b7100 is part of
larger4b64a0 routine, distinct from actor-to-actor44a0d0 interaction. Per-slot
checks scene pointer/enabled16/loaded17, object pointer, excludes flags10c000;
flag400 requires actor action/category byte actor25c+2==4; flags11c4 reject
categories2,7,11. Candidate block4b7560 computes position delta and mode-dependent
angle/range selection through44e030 (3D) or44df80 (XZ). It updates best angular
score, not simply nearest object:4b7618 rejects larger angle,4b762f requires
strict distance threshold,4b7635 records accepted score/object. Later blocks
mutate actor attachment/status and orientation. No new implementation for this
consumer has been written. Do not confuse it with existing interaction_probe,
and do not claim registration alone enables interactions.

On resume, verify checkout and continue this consumer or actual scene
texture/material/lifecycle integration. The host camera diagnostic still uses
explicit enabled=loaded snapshots; full scene activation remains unfinished.


### Resumed: live registry object/action candidate gates

User resumed after the explicit pause. Added complete4b7134..4b7195 flag/action
eligibility: reject10c000; flag400 requires category4; flags11c4 reject action
categories2,7,11. This category is actor25c+2, NOT AI category or actor type.
Unknown action(-1) returns-4 only when an unblocked object's flags need it.

messiah_scn_object_candidates walks owned registry slots0..127, resolves actual
scene snapshots and skips absent scene tokens, disabled/unloaded scenes and
empty object slots before accessing object flags. It uses CURRENT supplied
object flags, not the flags at registration. Output is eligible SLOT indices,
not a chosen target; duplicates from original registration remain separate slots.
Missing referenced live scene/object returns-4, duplicate matching snapshot
identities -1, budget/output shortage -2. Output array/count are atomic. World
wrapper reads owned registry and actor's prepared action_record[2]; it does not
invent category0 when animation/action preparation is missing.

check_scene_object_eligibility.py executes8192 original flag/action combinations
through4b7134, stopping at rejection or geometry entry without replacing calls.
All outcomes match,451 accepted. Covers combinations of every tested flag bit
and categories0..15. Native tests cover scene gating before missing object
lookup, slot ordering, current flags, unknown action and unchanged outputs on
capacity/missing-state failure. World test proves changing the owned action
category changes eligibility. All8 host ASan/UBSan tests pass; PS4 archive builds.

Next implement4b7560 candidate angle/range ranking (44e030/44df80), preserving
best-angle ordering, strict distance bound and tie behavior. Then connect actor
attachment/status/orientation effects. This consumer is separate from existing
actor-to-actor44a0d0 interaction_probe. Full scene activation and gameplay remain
unfinished; no playable PS4 executable/PKG or physical console verification.
Original assets remain local.


### Scene-object angle/range ranking and registry composition

Implemented4b7560..4b765a numeric ranking in messiah_scn_object_rank, after
eligibility. Delta spills to float; nonnegative mode uses XYZ squared distance,
negative mode XZ only. Normalize then clamp dot with supplied original facing;
44e030/44df80 sign is irrelevant after final abs. Preserve original extended
multiplications (double57.29577951307855, float11.377778053283691, float.087890625)
and x86 FPATAN. Score comparison uses unspilled extended angle, stored winner
angle is double. Distance is double-stored squared length, STRICT bound; bound
never shrinks. Equal-to-stored angle can replace earlier slot, even farther
away. Coincident points follow original unordered-dot clamp to+1 (approximately
180-degree score), no invented direction. Nonfinite used values fail atomically;
negative mode does not inspect unused Y inputs. Non-x86 atan2l fallback unverified.

Extended MessiahSceneObjectSnapshot with current positions aligned with object
descriptors. messiah_scn_object_select composes current gates, original slot
order and ranking with separate lookup/rank budgets. World wrapper uses owned
registry and actual prepared action category. Missing positions return-4;
selection state commits only after all candidates succeed. No actor attachment,
status/orientation effects or automatic threshold defaults are claimed.

check_scene_object_rank.py runs4096 complete original candidate blocks including
original angle helpers. All decisions match (1244 accepted); largest score delta
2.842170943040401e-14 degrees. IMPORTANT oracle limitation: observation hooks
prove every Unicorn FPATAN result has only a double-precision mantissa, whereas
native x87 keeps extended precision. Initial bit-exact check exposed this at
case3. Do NOT round production math to match the emulator artifact or describe
this as bit-exact proof at all selection boundaries. Harness explicitly bounds
score difference to1e-12 and requires exact decisions for these samples; hooks
only observe, never substitute original arithmetic.

Native tests cover strict range equality, farther equal-angle replacement,
coincident/XZ-degenerate inputs, nonfinite rollback, registry slot versus
snapshot order, failure after earlier accepted candidate, and owned-action
selection. All8 host ASan/UBSan tests pass; PS4 static archive builds. No playable
executable/PKG or physical PS4 gameplay verification.

Next trace/implement selection effects4b72e3 onward and caller-provided geometry
snapshots/threshold setup in4b64a0, then connect actual activation/scheduling.
Original data stay local. User requested continuation manually; get_goal still
reports paused for automatic scheduling, which must be resumed via user UI.


### Selected scene-object effects connected to owned actors

messiah_world_scene_object_interact now composes registry gates/ranking with
original selected-object branch4b72e3..4b7549/4b76a5. Requires fresh aim.selected
SIZE_MAX and explicit original ranking origin/facing/mode/bounds plus separate
stack28 reference. Successful selection publishes object position/radius150
and frame; clears actor23c and actor188 bit8, and also linked actor268's23c,
188 bit8 and138. Object240 is represented by scene+object tokens, not a host or
serialized pointer. Changed identity sets186 bit200; repeated identity clears
it; both set480. Other bits preserved. Missing linked actors fail before writes.

messiah_scn_object_frame implements original direction and two cross products
through420150. No cross-product renormalization. Retains shared frame's last
three translation floats (caller supplies previous target.matrix). Original
optional output matrix copy is represented by returned target.matrix; it does
NOT overwrite actor orientation. Vertical direction yields zero cross rows,
as original. Coincident/nonfinite geometry rejects atomically instead of
publishing original NaNs. All actor/linked state, target and aim remain unchanged
on failure. No winner returns1 unchanged: dispatch of alternative actor target
or no-target clear branches is still needed, not silently treated as equivalent.
Runtime field138 meaning remains unknown; introduced only to preserve exact clear.

check_scene_object_effects.py executes4096 complete original selected branches,
including actual cross helpers, no hooks. Native frame maximum observed error0;
original actor writes checked against explicit expected transitions, separately
covered by native composed world tests. Cases include repeated/new targets,
linked/unlinked actors, optional matrix output, vertical direction, preserved
translation. Native tests also cover distinct linked actor, self-link, equal
object tokens in different scenes, missing-link rollback, degenerate geometry
rollback and strict-distance no-winner preserving state. All8 host ASan/UBSan
tests pass; PS4 static library builds. No playable executable/PKG, gameplay loop
or physical PS4 verification. Assets stay local.

Next: implement dispatch of remaining4b71c9/4b7660 branches, resolve caller
geometry/threshold setup in4b64a0 and schedule this interaction with owned
scene/actor updates. The API now commits actual actor effects for selected
registered objects, but has not been inserted into a full game tick. Scene
activation/material backend and other previously recorded blockers remain.


### First controllable PC prototype, user-requested playable milestone

User asked for a small assignment toward a playable model, shifting immediate
priority from isolated original-runtime primitives to something controllable.
Added tools/play-prototype.sh and host viewer --play APP_DIR [frames] [capture|-]
[--demo]. Combines City1 S1R4 textured geometry with real CMP1439 Bob DCR/cache,
original BBRNIDLE.SKE native skeletal pose and textured mesh. Host-only OpenGL.
WASD camera-relative normalized movement, fixed60Hz gravity/jump, radius30
scene collision, downward ground probe/snap, camera collision, mouse orbit/zoom,
R respawn and Escape. Speed180/gravity600/jump260 are prototype values, NOT
original locomotion proof. Idle animation continues while moving; no full game
scheduler, AI, combat, possession, audio, save or scene streaming.

Initial run found animation sequence borrowing a stack-local animation view;
fixed by owning MessiahAnimation inside PlayActor. Initial floor-contact jitter
made jump unreliable; ray-based ground snap stabilizes it. Initial mesh rendered
legs below floor; aligns initial posed minimumY(-27.9271) with ground. Fixed
facing direction for movement. Selected-object runtime from232f158 remains
separate and is NOT automatically scheduled by this prototype.

Bounded360-tick demo: one jump, two landings, zero resets, grounded ending at
(-570.757,31,6580.78), horizontal travel270. GL texture readback passes. Captures
artifacts/play-prototype-06/07.png inspected: recognizable textured Bob and
City1, visible legs after alignment; incomplete scene transparency/lighting
still visible. These local images contain game assets and remain ignored.
User observed the earlier live window and commented Bob wriggled amusingly;
this is visual feedback, not yet confirmation of keyboard control or PS4 play.
Use SDL_VIDEODRIVER=x11 with xvfb-run: without it SDL selected live Wayland.
See docs/PLAYABLE-PROTOTYPE.md for commands, controls and limits.

Original full PS4 goal remains incomplete; goal tool still reports paused,
while user has repeatedly authorized manual continuation. Do not mark the full
port achieved from this host prototype. Next connect locomotion animations,
verify physical input and then select/implement PS4 renderer/input/package path.

Validation complete: all8 native host tests pass. Separate build/play-asan
viewer (AddressSanitizer+UndefinedBehaviorSanitizer, detect_leaks=0 for graphics
driver) passes the same360-frame demo without sanitizer errors. No leak-freedom
claim. Normal llvmpipe demo also passes, GL readbackPASS.

USER CONFIRMED LIVE PC INPUT: after opening the interactive prototype, user
answered "Ja, Bob gar att flytta och hoppa med" to the WASD/Space question.
This establishes actual local PC control and jumping, not original gameplay
parity or PS4 behavior. Interactive viewer was left open for the user (tool
session88398, logartifacts/play-interactive.log); verify current process before
closing/restarting it. No input automation sent to unrelated windows.


### Prototype locomotion animation follow-up

User requested commit/push and work on walking animations. Verified62a4b7a
already pushed/clean, then added owned three-clip views (all25 nodes):
BOBNIDL1.SKE165rows idle, BWKCYC1P.XXX48rows walk, BJMPBPOS.SKE27rows air.
play_actor_tick called once per successful60Hz physics tick with actual
resolved horizontal displacement and grounded flag. Reset teleport excluded
from travel. Walking phase = travel*rows/140; stationary/blocked returns idle,
air overrides walking. Idle/air advance.5row/tick, air clamps finalrow.
Transitions retain outgoing clip/row and blend quaternion/height for8ticks
using existing messiah_pose_evaluate secondary stream. State counters/logs
confirm render calls do not advance animation. This is prototype scheduling,
NOT original action machine/root motion. Rapid blend interruption may snap;
no dedicated landing animation. Model floor anchor now always evaluated from
neutral idle row0 (minY -34.2969), independent of initial airborne state.

Normal and ASan/UBSan viewer runs360frames pass:220idle/40walk/100air ticks,
6transitions;1jump/2landings/0resets/grounded, original endpoint unchanged.
Graphics leak detection disabled as previously. Final GL readbackPASS. Inspected
artifacts/play-walk-contact-sheet.png: distinct walk, elevated jump, neutral
idle with feet visible. Demo writes walk/air samples at80/110 when capture is
provided. Local original-assets screenshots remain ignored. Only host prototype
changed; no new PS4 executable/package or hardware-play claim.


### Controller and first native GPU checkpoint

User authorized controller + PS4 graphics work, then asked continue. No physical
controller available: user explicitly selected continue without one. Added SDL
controller hotplug, radial18%deadzone, normalized axes, Cross/A jump edge,
Triangle/Y respawn and Options/Start pause (P keyboard). tests/test_play_input.c
virtual SDL test passes attachment/deadzone/diagonal/right-stick/button edge/
detachment/reconnection. No physical gamepad proof. Test target requires host
viewer and MESSIAH_BUILD_TESTS=ON and no actual attached SDL controller.

Added independent native/ps4 Vulkan scene diagnostic with depth, CPU projection,
6408 vertices from actual S1R4, diagnostic material colors, native ScePad camera
control, and checked VideoOut presentation wrapper. This is NOT the playable
Bob loop. GPU host offscreen uses optimal render target and transfer-buffer
readback; initial linear-color attachment was invalid on NVIDIA and was fixed.
Final artifacts/vulkan-city1-validation-03.log has no validation errors;
artifacts/vulkan-city1-03.png inspected. Own code links existing read-only local
ScummVM-PS4/.tools/opengnm-stack archives, no sibling modifications. ELF/SELF
build works via tools/build-ps4-graphics.sh; see docs/PS4-GRAPHICS.md.

shadPS4 executable /run/media/nichlas/Kingston1TB/ut99-orbis/build/emulator-unpacked/
squashfs-root/usr/bin/shadps4 is0.18.0/e3ce810. First --mount data nested path did
not expose scene. Successful launch uses --override-root absolute build/gpu-ps4/
runtime with ignored local symlink S1R4.3dx to original and /app0 fallback. Original
assets never copied into git. Native SELF SHA3425f549b0c3f9aab6e452c043f487297dfde4fbc58de312b84f748a477a0d4f.
Image artifacts/gpu-shadps4-capture.png shows actual room geometry; app log at
/home/nichlas/.local/share/shadPS4/data/messiah-gpu.log reports540+frames. This is
emulator evidence ONLY. PS4 physical gameplay/package untested. Emulator startup
warns missing libc/stubbedcalls but progressed through GPU draws. SIGINT did not
stop bounded run; stopped ONLY exact matching diagnostic shadps4 process with
SIGTERM after screenshot. --override-root selects game folder, NOT user-data
isolation; use portable user dir or XDG_DATA_HOME for future isolated profiles.
Next add textures to this GPU path, then Bob and shared prototype simulation.


### Textured native GPU rendering and actual depth correction

Continued afterf50c5a4. GPU scene now loads all81 embedded8-bit S1R4textures,
converts palettes toRGBA, uploads linear sampledSRGB images, builds per-material
batches and draws perspective-correct UVs. Host and PS4 framebuffer paths both
useSRGB. External STM/material effects remain unsupported; bright green surfaces
also appear in hostreference. This backend still has no Bob or player simulation.

Native first texture test failed EndCommandBuffer=-8. Read-only inspection of
local vk_ps4_CmdDraw showed rejection of nonzero firstVertex with fetched inputs.
Fixed application by rebinding vertex-buffer byte offset perbatch, drawingfirst0.
Shared stack untouched. Next emulator screenshot drew textures but had occlusion
differences. Added depth_probe.c: bignearblue triangle then smallerfarred.
Host passed; native wrongly showed redcenter/blueborder, proving depth failure
rather than a material-table snapshot bug. Source inspection found ICD depthclear
bits remain active untilEndRenderPass. Fixed app with clear-only pass depthSTORE,
EndRenderPass, then compatibleLOAD pass for scene draws. Dependencies include
color/depth reads/writes and early/late fragment stages. No driver patch.

Verified depth probe afterfix: host and shadPS4 each294912bluepixels, zero red,
center(0,0,255). tools/check-gpu-depth.py verifies coverage/background/occlusion.
Host depth/city captures have no Khronos validation warnings/errors. Finalscene
artifacts/vulkan-city1-depth-fixed.ppm versusgpu-shadps4-city1-depth-fixed.png:
RGBmeanabsoluteerror0.0001779514/255; only6of921600pixels differ>8 anychannel.
Visually inspected matching room, texturing and depth. Emulator log300+frames,
no physicalPS4proof. TestedSELF e5a70e1a004a812e5fa7ff76ce9b40681ea7acdb9da7f052a6dfc184eb9c69ef.
All8native tests pass; virtualcontroller testpasses; PC360-frame playable demo
still1jump/2landings/0resets/grounded,220idle/40walk/100air/6transitions.

Emulator profile is now isolated: workdirbuild/gpu-ps4/emulator-run withuser/.
App rootbuild/gpu-ps4/runtime containsignored S1R4.3dxsymlink. --env flag didnot
reach OpenOrbisgetenv: the first intendeddepthrun actuallyrancity, nevercounted
asdepthproof. Explicit empty/app0/depth-check reliably selectsdepthprobe. Latest
markerremoved and no emulatorprocessleft. ControlDEPTHhostenvworksnormally.
Earlier automatic-goal activation invalidated running toolsessionhandles; checked
actualprocesses/logs before resuming remainingchecks. Full usergoal nowACTIVE.

Next: factor Bob's ownedmodel/animation/mesh preparation outofPCOpenGL adapter,
append its textures and posedmesh tothisGPU path, then share fixed-tick movement/
collision/camera withPS4input. Keep prototype scheduling distinct from original
actorVM/AI/lifecycle; original native runtime integration remains necessary.
NoPKG yet and no physicalconsoleplay. tools/build-ps4-graphics.sh buildsSELFonly.

## 2026-11-10: shared Bob animation model in native Vulkan

Extracted renderer-independent `native/src/play_model.c/.h` from the PC
OpenGL actor adapter. Owns original Bob assets, textures, three animation
clips, blend scheduling and posed world-coordinate mesh generation. PC adapter
now only uploads textures and draws that shared mesh.

Vulkan diagnostic accepts optional host fourth argument `app-directory` and
adds Bob's original model/material batches to City1 (62,286 total vertices).
PS4 loads actor assets from `/data/messiah` or `/app0/app` alongside scene
fallback. Local ignored runtime `app` symlink points to extracted installation.
Actor uses linear/clamp sampling and alpha discard; scene keeps nearest/repeat.
Native idle advances at fixed 60 Hz with elapsed-time accumulator. Body is
anchored at City1 diagnostic floor y=0; there is NO native actor movement or
collision yet. Left stick still moves camera target. PC movement and animation
scheduling remain prototype behavior, not recovered original action VM.

Verification:
- `artifacts/play-model-refactor.log`: PC 360-tick demo passed texture readback,
  one jump, two landings, no resets, final (-570.757,31,6580.78), animation
  counters 220 idle / 40 walk / 100 air / 6 transitions.
- All eight host core tests passed after refactor.
- Vulkan host validation capture `artifacts/vulkan-bob-idle.png`: textured Bob
  visible in City1; no validation messages in capture log.
- Host depth regression `artifacts/gpu-bob-depth.ppm`: 294912 blue, zero red.
- OpenOrbis build passed; SELF SHA256
  `90cab742b481aad34b70fc9880e1a5ad8a44f96852bfe1f9626920e636aff068`.
- Exact native SELF ran in isolated shadPS4; screenshot
  `artifacts/gpu-shadps4-bob.png` visually confirms Bob, wings and City1.
  Native log reached at least 240 frames at 62286 vertices. Known emulator
  stubs/compiler warnings remain. Temporary emulator stopped after capture.
- No physical controller, physical console, PKG or complete-game validation.

Next: share PC movement/collision/camera simulation with native renderer and
map ScePad to that simulation; retain virtual input tests and deterministic
PC demo. Real action scheduling, scene lifecycle, AI, audio and other runtime
integration remain incomplete. Bright green scene special materials remain.

## 2026-11-10: shared movement and native PS4 locomotion

Extracted PC collision workspaces, fixed-60Hz prototype movement/gravity/jump,
floor snap and camera sweep into `native/src/play_motion.c/.h`. Both renderers
now use the same implementation. Native ScePad left stick moves Bob, Cross
queues a jump edge, right stick orbits, Triangle resets and Options toggles
pause. Failed/disconnected input clears stale button state/jump request.
Native animation follows resolved travel/grounded state. Actor position comes
from the collision sphere rather than the previous hardcoded floor anchor.
This is still prototype movement atop recovered collision, not original actor
physics/action scheduling, and controller behavior has no physical validation.

A local ignored `/app0/play-demo` marker enables the identical 360-tick
script used by the PC regression (walk ticks60..149, jump90), then verifies
jump/landing counts and precise endpoint before returning. Marker was removed
by test cleanup; ordinary build starts interactive mode.

Evidence:
- `artifacts/shared-motion-pc.log`: readback PASS; 360 ticks, 1 jump, 2 landings,
  no resets, final (-570.757,31,6580.78), animation counts220/40/100 and6transitions.
- Host Vulkan and OpenOrbis targets built; eight core tests passed.
- SELF SHA256 `44836b936d45cbcc3d4581ebd00b890473bde3e119de0a310a60fac835aec5a8`.
- shadPS4 native log `build/gpu-ps4/emulator-run/user/data/messiah-gpu.log`
  reached360ticks, identical endpoint/counters, `native_play_demo=PASS`.
  Emulator log `artifacts/gpu-shadps4-motion.log` reports guest exit status0;
  wrapper later terminates emulator shell (143), not a failed guest demo.
- Screenshot `artifacts/gpu-shadps4-motion.png` captures the air pose: Bob's
  exaggerated original flip extends beyond top of image. Physics tests pass,
  but jump framing needs work. Do not describe visual gameplay as finished.
- No physical controller/PS4, PKG, scene lifecycle, original action scheduler,
  AI/combat/possession/audio/save or complete-game verification.

Next: improve shared camera framing for animated Bob and verify native
controller mapping with virtual input; continue original runtime integration
and eventual console packaging. Keep prototype-vs-original limits explicit.


## 2026-11-10: posed camera framing and shared radial controller decoder

Continued at user request after status report. Replaced collision-center camera
framing with shared `play_camera.c/.h`: current posed world AABB center, 50-degree
vertical FOV, actual aspect and 15% viewport margin. Desired distance fits all
bounds corners, then existing scene camera collision constrains that distance.
The GL adapter retains one prepared posed mesh per rendered frame for bounds and
drawing; no duplicate skinning. Native Vulkan uses its current posed vertices.
Camera fitting is prototype behavior, not recovered original scheduling. Direct
pose following can still move abruptly; smoothing remains outstanding. In tight
spaces collision can override fitting and crop/obstruct Bob; no universal claim.

Added SDK-independent `play_pad.c/.h`, consumed directly by native ScePad reads.
Native axes now normalize both byte endpoints and share SDL's radial18% deadzone
and diagonal response curve. Cross/Triangle/Options new-press semantics, failed
reads and disconnect reset are tested with synthetic raw samples. Compile-time
checks tie the decoder's masks to the actual OpenOrbis SDK button constants.
Physical controller and emulator controller transport remain unverified.

Verification:
- Ten host core/camera/pad tests PASS; virtual SDL controller test PASS.
- PC360-tick normal and ASan/UBSan runs PASS, texture readback PASS, jumps1 /
  landings2 / resets0 / grounded1, endpoint(-570.757,31,6580.78), animation counts
  220idle/40walk/100air/6transitions unchanged. Driver leak check disabled as before.
- `play_framing max_extent=0.507708 clipped_frames=0` on PC and shadPS4 over all
  360frames. Extent1 is viewport edge. Both demos now fail on clipped bounds.
- Local PC logs: artifacts/play-camera-01.log and play-camera-asan-01.log.
  Inspected artifacts/play-camera-contact-01.png (walk/air/idle) and native
  artifacts/gpu-shadps4-camera-01.png: whole body visible during flip.
- OpenOrbis SELF built and exact artifact tested in isolated shadPS4:
  SHA256 ce7d9f80a5043de498d0552227284929aaeff866eb0e39957372ebf372868038.
  `artifacts/gpu-shadps4-camera-app-01.log` ends native_play_demo=PASS at360ticks;
  emulator log artifacts/gpu-shadps4-camera-01.log. Wrapper stopped only its own
  emulator afterward and removed play-demo marker. Original assets remain local.
- Updated stale README and graphics/prototype descriptions. No PKG or physical
  controller/console test, original action scheduler, full scene lifecycle,
  AI/combat/possession/audio/save or full game validation.

Next: improve temporal camera behavior and connect original runtime/gameplay
services. Keep movement prototype and original-engine integration distinct.
Camera/input checkpoint prepared for commit and push at user request; based on
HEAD8dc4199. User also requested a visible interactive shadPS4 window.
Launch with the isolated build/gpu-ps4/emulator-run profile and no play-demo
or depth-check marker; keep the interactive window open for the user.

## 2026-11-10: first shared native audio slice

User confirmed visible prototype worked before closure, requested the rest of
actual gameplay including audio, then explicitly requested commit and push.
The visible Wayland run was killed by systemd at15:06:47 when its parent scope
failed with oom-kill, not by a demo timer; earlier X11 SDL startup had trapped.
No automatic interactive relaunch. Bounded audio emulator tests disable core
dumps in their launcher to avoid huge crash-dump pressure.

Implemented `messiah_audio.h` / `native/src/audio.c`: bounded borrowed RIFF PCM
8/16bit mono/stereo views, validated IDX lookups (case/slash normalization,
first-match semantics), 32voice mixer, rational sample-rate cursors, linear
interpolation, looping, independent channel gains, stop handles, pause and
saturation. Caller owns synchronization/sample lifetimes. All archive records
are validated before returning a name match. No original sample-ID/VM claims.

Shared `play_audio.c` seeks seven original WAVs from seffx/espeek without loading
whole archives. Explicit prototype events are low-volume City1 loop, sequential
Bob foot variants every70grounded units, wing on jump and voice on landing after
jump. These are prototype travel/jump mappings, not original keyframes/sample
selection. SDL callback+device lock and native ScePthread+mutex+512frame
SceAudioOut sink use identical mixer code. Checked startup/output/shutdown;
thread joined before freeing sample data. Pause silences without advancing
voice phases. PC can use MESSIAH_NO_AUDIO=1 for graphics-only diagnostics.

Validation:
- All480effect and1102speech WAVs parse. Full source PCM hashes and metadata
  match Python wave for63,572,477source frames. tools/check_audio.py reproduces
  comparison; artifacts/audio-corpus-comparison.json is local evidence.
- Eleven host tests PASS, normal and ASan/UBSan. Native audio tests cover hostile
  container/index sizes, exact samples, resample/loop/pause, stale handles,
  capacity, stereo gains and clipping. Virtual SDL controller regression PASS.
- PC360tick normal output and sanitized SDL-dummy run PASS. Texture readback,
  endpoint(-570.757,31,6580.78), jumps1/landings2/resets0, 220idle/40walk/100air/
  6transitions and framing0.507708/zero clipped frames unchanged. Graphics leak
  detection remains disabled. Logs artifacts/audio-asan-tests.log and
  play-audio-asan-01.log. Both final demos now require4sound events, nonzero mixed
  output and no device error in addition to movement/camera assertions.
- Recorded actual SDL output through a temporary null sink: final PC test PASS,
  960000recorded samples,551660nonzero,peak16444. Original PULSE_SINK env was
  ignored by default-device selection; initial silent capture was a routing
  failure, fixed in harness by moving only the test-app stream to its test sink.
- Native SELF SHA256:
  b0d5002f9d5fb1023f0333c16f95b8c94b054d3a9061668486ec3fff5a6e1b1f.
  Exact artifact passes360ticks in isolated shadPS4: native_audio_demo=PASS and
  native_play_demo=PASS, same endpoint/counters/framing; audio events4/error0.
  Final native output capture2870400samples/2164060nonzero/peak16246. Audio wall
  clock is independent from deterministic demo ticks. This confirms host-server
  signal delivery through SceAudioOut, not physical speaker/console audibility.
- Local evidence artifacts/audio-pc-loopback.json, audio-native-loopback.json,
  audio-native-app.log, audio-pc-run.log and audio-*-final-check.log. Raw captures
  ignored/local. Exact temporary launcher /tmp/messiah_audio_loopback.py.
  Test recorder/emulator stopped, temporary Pulse module unloaded, play-demo
  removed. Original game data remains local; no PKG/physicalPS4 result.

Updated docs/AUDIO.md and current mission sequence. Next: original sample
catalog/IDs and VM Sample/Stop/Volume/Playing dispatch, actor/action sound
lifecycle, spatial effects and Ogg music, then recovered frame scheduler/scene
population/possession integration. Full game remains incomplete. Commit/push
this bounded verified audio checkpoint at user's explicit request.

## 2026-11-10: sound IDs, original VM sound dispatch and live variant selection

User asked to continue twice. Continued from b834f04; first added original sound
metadata/VM decoding, then recovered variant selection and connected that
selector to actual prototype footstep/wing playback. No complete-game claim.

- `messiah_cmp_sounds`: full-CMP-validated section0 span, count1954, stride264,
  name bound120. Loader4b2ebb and48a652 establish direct sound-ID table order.
  All1831nonempty records' stored IDs140 match ordinal;123empty slots.
  1830names resolve in local archives. ID741 (PC/SOUND/ACTOR/COP/4BACKUP.WAV)
  is absent; no fallback guessed. The catalog checker reports that coverage gap.
- `messiah_variable_bits`: bounded44db10-style raw8byte record reference,
  globals, parameter redirects and raw immediate parameter payloads. Never
  converts serialized+4 tokens to native pointers. Explicit errors on unsafe
  indices; no fabricated zero position.
- Native VM sound types5/44/57/77 implemented with decoded request callbacks.
  These are top-level types, NOT Call4 subcodes. Original enabled gate is exact1;
  service configuration0unknown fails,1enabled requires sink,2explicit disabled
  skips operands. Play/Stop may use actor position for negative signedword8 or
  a raw vector ownership token otherwise. Volume always selects current actor.
- Type77 clears coreflag04000000 before decoding/query, then sets it for a hit.
  World bridge forwards services and uses owned Direction mutation. No automatic
  suspend/resume scheduler implied. Missing services fail; earlier flag clear
  remains on a later error as in original sequencing.
- tools/check_sound_dispatch.py:16384complete original dispatch comparisons,
  4096pertype, real scalar/reference helpers; only terminal audio functions
  hooked. Includes disabled gate and77 flag mutations. PASS.
- `messiah_sound_select`: original48ab1f..48ad1a class/threshold/link/repeat
  selection, supplied class and percentage snapshots, mode2, byte122 override,
  bounded links/traversal. This begins AFTER delay/availability and finishes
  BEFORE loading/voice allocation/history commit. No manager-stage overclaim.
  tools/check_sound_select.py:8192/8192 synthetic+original-corpus comparisons PASS.
- Prototype audio now owns a validated CMP copy and ten WAVs (adds wing2/3/4).
  Steps and wings call recovered selector. PRNG is existing439d30 helper with
  explicit separate prototype snapshot1,2,3; maskUINT32_MAX/mode0/history0.
  This is not original shared RNG cadence or startup seed. Frame scheduler and
  event timing remain prototype. Unsupported selections signal explicit error.

Validation/evidence:
- Twelve host tests PASS normal and ASan/UBSan, including new soundscript tests,
  full world sound forwarding/owned wait flags and hostile selector indices/
  budget cases. Virtual SDL controller regression PASS. Logs
  artifacts/sound-final-host-tests.log and sound-final-asan-tests.log.
- Sanitized PC360tick demo PASS, SDLdummy (driver leak check disabled). Normal
  PC readback PASS;4audio events/2variant selections. Movement remains
  endpoint(-570.757,31,6580.78), jumps1/landings2/resets0/grounded1,
  animation220/40/100/6transitions, framing0.507708/zero clipped frames.
- Exact OpenOrbis SELF tested:
  dfa823495dcfc25753e4858c266fe41a95137549f0db285963844f989cbe659d.
  Isolated shadPS4 completes360ticks, native_audio_demo=PASS and
  native_play_demo=PASS. Guest logs exit0; emulator then hits its own
  process.cpp exit SIGTRAP. Core limit0 in launcher; do not call this a guest
  gameplay crash or mistake it for a complete interactive stability test.
- Actual audio output recorded on a temporary private null sink, routing only
  descendant test-app streams. PC960000samples/539946nonzero/peak16809;
  native2803200samples/2133910nonzero/peak16285, bothPASS. Initial test harness
  raced a disappearing completed stream; fixed by checking stream liveness.
  Artifacts sound-variants-{pc,native}-loopback.json and native-app.log preserve
  final results. /tmp/messiah_audio_loopback.py is the exact temporary launcher.
  Test sink/recorder/emulator stopped and play-demo marker removed.
- Oracle JSONs: artifacts/sound-dispatch-oracle.json, sound-selection-oracle.json,
  sound-catalog.json. Original assets, disassembly, captures and binaries local.

Next required: full sound-manager connection between VM callbacks and playback,
including actor/position ownership, delay gates, class snapshot collection,
resource/cache/voice lifecycle and original decibel volume/stop behavior. Do
not substitute linear prototype gain for exact original SampleVolume. Then
connect action sounds/music/spatialization and recovered world frame scheduling/
scene population/possession. Physical PS4, PKG and complete game still unverified.

## 2026-11-10: VM sound callbacks connected to owned SDL/SceAudioOut playback

User explicitly requested connecting the sound layer, then asked status while
work continued. Implemented actual VM->owned sound bank->mixer->platform path,
not only event decoding. Prototype event timing remains diagnostic. No claim
that the original whole-game frame scheduler now runs.

Core/control:
- Added messiah_sound.h/sound.c: ordered active instance snapshots, actor/
  attachment/position matching, first-match Stop/Volume/Playing semantics.
  Exact signed16 wrap40*volume-4000 then clamp[-4000,0]; native PCM gain uses
  centibels conversion. Zero Volume on a started buffer stops it; initial0
  volume does not mean silence. Original nonspatial Stop ignores actor owner;
  spatial Stop clears the relevant ownership field. Playing ignores stop flags
  until cleanup, matching the represented original state.
- tools/check_sound_controls.py passes20480complete original48a150/280/330/400
  comparisons, only low-level buffer-stop hooked. Includes ordering, multiple
  actors, wrap/extremes, strict .01 Manhattan and unordered NaN behavior.
- Added mixer gain/active-handle APIs; they preserve cursor and reject stale
  handles. Adapter clears a completed handle only at explicit cleanup stages.

Playback/cache/world binding:
- play_audio.c now lazily loads arbitrary selected original archive WAVs into
 64entry/64MiB cache; one bounded incoming WAV may temporarily add64MiB. Sample
  bytes are pinned while voices remain in the32entry newest-first owned list.
  WAV/index I/O runs outside audio device lock. Cache eviction never invalidates
  live PCM pointers. Missing assets and capacity remain explicit failures.
- PlayAudioScriptContext + separate MessiahScriptCalls.sound_context connect
  all four operations while retaining independent general engine/Direction
  context. Existing prototype now emits real VM Sample commands through those
  callbacks; default ambient owner0 survives actor reset.
- Found/fixed local/global vector-offset ambiguity: raw reference resolver now
  also retains space/index, not only serialized+4 bits. World bridge resolves
  each actual owner buffer, publishes live position and native actor handle.
  Equal local/global offsets tested with distinct positions. Immediate tokens
  require an explicit resolver; no raw-pointer dereference/fabricated position.
- Optional play_audio_attach_world on a nonprototype bank registers removal
  cleanup. Successful actor removal automatically stops/releases its sounds;
  world teardown publishes owners then a final invalidation. Audio and world
  can be destroyed in either order. Another sink cannot silently replace it.
  This is a native ownership contract, not original deletion-timing parity.
- Positive sample delays are owned/global-to-bank and advanced by explicit
  play_audio_update ticks, once per world frame. Host publishes movement/class/
  RNG snapshots; this does not invent original frame order/shared RNG cadence.
  Negative delay modes and nonzero Sample parameter fail pending semantics.

Verification:
- Thirteen host tests PASS normal and ASan/UBSan. New hermetic test binds real
  VM commands to mock-device PCM mixing: exact volume gains, multiple owners,
  stop/query/cleanup, natural end, missing asset isolation, capacity and delay.
  It exercises66sample names for64cache entries and both world/audio teardown
  orders. Core world tests cover namespace provenance and removal notifications.
  An interim test fixture naming collision was fixed; final logs come from
  successful fresh builds, not execution of stale test binaries.
- artifacts/sound-binding-host-tests.log and sound-binding-asan-tests.log;
  sound-binding-dispatch-oracle.json retains16384matching dispatch comparisons.
  Core control oracle: artifacts/sound-controls-oracle.json. Virtual SDL test
  passes. Sanitized PC360tick demo passes SDLdummy, with driver leak detection
  disabled as before; play-sound-binding-asan-01.log.
- Actual device VM diagnostic: MESSIAH_AUDIO_SCRIPT_PROBE=1 on PC, or ignored
  /app0/sound-script-check marker on SELF. Executes play/query/volume/query/
  stop/query, checks flags and real mixer progress, then exits. Marker absent
  for interactive play. PC and shadPS4 report script audio PASS with recorded
  output. Separate normal360tick demos also pass with original endpoint/
  counters/framing,4audioevents and4VMsoundcalls. Foot/wing selection preserved.
- Final exact SELF tested in isolated shadPS4:
  0c7c2bbdee577a246712ed97e2459983baec949757a773d9c7fdae676f7b5c09.
  Both native_script_audio=PASS and separate native_audio_demo/native_play_demo
  PASS. Logs artifacts/sound-binding-native-{probe,main}-complete-app.log.
  Native probe loopback681600samples/9716nonzero/peak9223; native movement
  2755200samples/2108406nonzero/peak16076. BothPASS, actual host-server signal.
  PC probe/main captured results are sound-binding-pc-*-final-loopback.json.
- Final launcher /tmp/messiah_audio_binding_loopback.py routes only descendant
  test streams to private temporary sink. Recorder/module/own emulator stopped;
  play-demo and sound-script-check markers removed. Core limit0. Original assets,
  recordings, disassembly and binaries remain local. No PKG/physicalPS4 test.

Remaining: complete original speech replacement, negative delays/extra Sample
parameter, full actor-class collection/shared RNG and frame scheduling, then
spatial attenuation/panning/reverb/random pitch and Ogg music. Owned spatial
metadata/control is connected; output is nominal-rate stereo. Continue world/
scene/action/possession integration after this bounded audio checkpoint.


## User-requested pause — 2026-11-10T16:30:23+01:00

User: "du kan ta en paus nu". Stop implementation and interactive launches;
retain this worktree and local evidence. No active backend goal exists.

- HEAD remains e69dc2a on main. This continuation has28 modified/untracked
  project files, including this handoff; nothing from this continuation has
  been committed or pushed. Existing committed/pushed work is preserved.
- Sound binding implementation and documentation are saved above. Final fresh
  host and ASan/UBSan builds each pass13tests, including cache eviction and both
  world/audio teardown orders. See sound-binding-host-tests.log and
  sound-binding-asan-tests.log. Do not count earlier stale test runs; the fixture
  naming conflict was corrected and final builds verified successfully.
- Exact tested SELF remains build/gpu-ps4/runtime/eboot.bin, SHA256
  0c7c2bbdee577a246712ed97e2459983baec949757a773d9c7fdae676f7b5c09.
  VM audio probe and360tick movement demo both passed in shadPS4 with actual
  recorded output. Host/emulator evidence does not establish physical PS4.
- At pause, both play-demo and sound-script-check markers are absent and there
  are zero temporary Messiah test audio sinks. No new interactive launch.
  Original assets/recordings/binaries remain local and ignored.
- On resume, start with git diff and this final checkpoint. Review/commit/push
  the saved sound binding before further expansion; do not rebuild or rerun
  identical checks blindly. Remaining audio semantics and game integration are
  listed in the preceding checkpoint. No PKG, physical test or full-game claim.

## 2026-11-11: resumed; original sound cooldown ordering corrected

User resumed work toward original-game parity. Preserved the existing uncommitted
sound-binding checkpoint and inspected current code/original x86 locally.

- Added messiah_sound_admit in sound.c/h: original delay admission with explicit
  resource-manager presence, signed-negative countdowns, force bypass and reload.
  Unknown manager state remains an explicit error when required.
- Fixed live play_audio_script positive cooldown reload ordering: the original
  reloads before selection/loading, including failed attempts; our adapter had
  reloaded only after successful playback. New VM-to-mixer regression verifies
  failed position resolution, skipped immediate retry and expiry/retry success.
- tools/check_sound_delay.py passes218452 original-x86 comparisons over all65536
  countdown values, manager presence/absence and force branches. The manager
  lookup is hooked, not implemented by this oracle. See sound-delay-oracle.json.
- Fresh host and ASan/UBSan/LeakSanitizer suites each pass13tests. Initial sanitizer
  execution failed because LeakSanitizer cannot run under the sandbox's ptrace;
  approved execution outside the sandbox passed. Logs sound-delay-{host,asan}-
  tests.log and build logs are local in artifacts/. OpenOrbis static build passes.
- Existing tested SELF is preserved. No new SELF/emulator/PKG/physicalPS4 test.
  No commit/push performed; previous dirty changes remain intact.

Next: recover/bind the low-level resource-manager presence used by negative
countdowns (419400 ->4193c0 resource lookup and active-buffer list), speech actor
state at+16d/+16e, and Sample parameter stored as signed16 at sound+202. Do not
replace that resource-level query with actor-level SamplePlaying. Negative reloads
and nonzero Sample parameter still fail in playback. Then continue frame/scene/
action/possession integration per docs/MISSION.md. Full game remains incomplete.

## 2026-11-11: negative sound delays connected to resource identity

User: "topp ta nästa steg". Implemented next bounded sound-manager integration.

- Original419400 ->4193c0 resolves ID to resource, then searches active buffers
  by resource pointer. Added messiah_sound_resource_present over owned started
  voices. Actor/position/stopping flags do not replace resource identity.
- Live Sample now supplies this snapshot to delay admission under device lock;
  signed-negative countdown/reload values work. Nonzero parameter still fails.
  Nonempty catalog IDs must equal their ordinal, ensuring unique resource IDs.
  Shared PCM names retain separate IDs; selected variants register their own ID.
- Native lifetime remains explicit: stop/end are retained until play_audio_update;
  owner removal retires immediately. No original whole-frame timing claim.
- New tools/check_sound_resource.py executes original419400/4193c0 for8192cases;
  only virtual active-list getter is hooked. PASS across missing resources,
  sentinel/null/circular lists, multiple buffers and ID matches. Evidence:
  artifacts/sound-resource-oracle.json. No complete backend-emulation claim.
- Fresh host and ASan/UBSan/LeakSanitizer suites pass13tests. Added VM->PCM cases:
  cross-owner gating, shared-WAV separate IDs, long tick updates, natural end,
  stop-before-cleanup, owner removal, linked variant vs root, duplicate-ID reject.
  artifacts/sound-negative-{host,asan}-tests.log and corresponding build logs.
  OpenOrbis static libraries build; sound-negative-ps4-build.log.
- Existing tested SELF preserved. No new GUI/emulator/PKG/physicalPS4 run, no
  commit/push. Earlier dirty work remains intact. git diff --check passes.

Next: nonzero Sample parameter (signed16 sound+202), speech replacement and
actor countdown state+16d/+16e, then world frame/scene/action/possession wiring.
Original stop wrapper41ad50 ->4162d0 marks buffer state and calls virtual stop;
exact backend retirement/frame scheduling remains to recover independently.

## 2026-11-11: Sample duration and owned speech replacement implemented

User requested the next part. Continued in the existing dirty checkout.

- Recovered Sample parameter as low16 duration at sound+202; original48ada0
  decrements nonzero modulo16 until zero, clears loop and sets stopping. Native
  helper handles explicit tick batches; -1 means65535ticks, zero no duration.
  Spatial expiry stops the mixer voice; original nonspatial branch does not,
  so native output preserves that distinction. Cleanup remains explicit.
- Recovered speech root admission override48a67d and selected-speech transition
  48a6e9: byte123 marks speech; actor+16e matches previous selection/root+136,
  actor+16d overrides root delay. Prior nonzero ID is stopped, selected ID low16
  and delay low8 become actor speech state before loading (even on failure).
- Added bounded bank-owned speech states (4096owner cap); owner removal and bank
  destruction free them. Explicit update ticks decrement speech byte counters.
  Selected speech variants can create state even from nonspeech roots. Existing
  world/script owner tokens work; original actor cadence/possession copying is
  not wired. Speech-state copy in original43c4fd is a next target.
- Selection history and consumed RNG now commit before resource load, retaining
  original partial effects on failure. Missing files still report errors.
- tools/check_sound_speech.py passes65536duration cases,8192speech transitions,
  4spatial/nonspatial expiry branches against original x86. Terminal Stop/backend
  and active-buffer query are hooked; spatial coordinate stage excluded. Evidence
  artifacts/sound-speech-oracle.json; no full-engine equivalence claim.
- Fresh host + ASan/UBSan/LeakSanitizer each pass13tests. Expanded VM->PCM checks
  duration expiry, -1 wrapping, nonspatial behavior, speech replacement, missing
  replacement file, multiple owners/shared cooldown and removal. Corrected test
  expectation for shared root cooldown after another owner's request. Final
  sound-speech-{host,asan}-tests.log are clean. OpenOrbis static libraries build.
- Tested SELF preserved. No new emulator/PKG/physicalPS4 run or commit/push.
  Documentation updated; git diff --check clean. Original data remains local.

Next: original world frame/actor scheduling and speech-state copying/reset during
possession (43c4fd and actor+16e writers), then opening-scene action/actor wiring,
spatial audio and music. Sample duration and speech replacement are now connected;
do not repeat them as missing work. Complete-game and physical-console gates remain.

## 2026-11-11: world speech ownership and actor230 countdown stage

User requested the next step. Corrected an investigation error before adding
any possession behavior:43c4fd is particle-copy code around43af10, not an actor
speech/possession copy.43deca is also particle context. Prior handoff next-step
claims about those offsets are superseded. Do not infer actor speech copying
from overlapping particle fields. Actual possession leads:44cb4e body geometry
and4479b0 attachment; full possession remains unimplemented.

- MessiahWorldActor now owns its speech ID/countdown. Attached play_audio resolves
  the live world owner instead of maintaining a separate speech copy. Unknown
  owners fail. Audio teardown/recreation preserves actor speech state; world
  removal still stops/releases its voices. Standalone banks keep bounded state.
  Attaching a bank with standalone speech records fails rather than discarding
  state or merging token namespaces.
- New messiah_world_actor_step_speech traverses actor230/attached_next chain and
  decrements each nonzero byte once, preserving IDs. Full validation before
  mutation rejects invalid links/cycles/budget exhaustion. Not a whole scheduler.
- play_audio_update does not tick world-owned speech anymore. Caller must invoke
  actor speech stage once for the appropriate active root. Diagnostic standalone
  banks retain explicit ticks. No invented possession/copy/reset behavior.
- tools/check_world_speech.py passes8192chains/130960actors against original
 463020..463058 without hooks, comparing complete record bytes. All256countdown
  values covered; evidence artifacts/world-speech-oracle.json.
- Fresh13host and13ASan/UBSan/LeakSanitizer tests pass. End-to-end world VM->PCM
  fixture covers live owner writes, no double ticking, chain order/budgets/cycles,
  expiry/replacement, state persistence across audio recreation, attach-state
  rejection and teardown. Initial fixture registry allocation limit was too small
  for3actors and was corrected. Final logs world-speech-{host,asan}-tests.log.
  OpenOrbis static build passes; world-speech-ps4-build.log.
- Existing tested SELF preserved; no new emulator/PKG/physicalPS4 execution,
  commit or push. All previous dirty work retained; git diff --check clean.

Next: connect the recovered actor-update stages into an explicit frame order;
trace actual44cb/4479b0 possession/attachment rather than particle copy routines.
Speech stage API is ready, but the prototype has not become the original whole
world scheduler. Opening-scene actors/action/possession, spatial output/music
and physical-console gates remain outstanding.

## 2026-11-11: real actor attachment4479b0 and active-list removal

User: "ta nästa". Implemented attachment core and native world adapter, following
the actual actor routines rather than particle-copy offsets.

- New native/include/messiah_attachment.h and native/src/attachment.c reproduce
 4479b0 plus4465a0/441840 list removal over bounded owned snapshots. Child inserts
  at parent230, child268 points to parent,224 stores low16 mode,194 state flags
  update,60/64/68 zero, and negative full32 mode binds model+4c to parent78.
  Removal chooses5d25b0/b4 by type18d bit8, preserves child's stale26c/270 values.
- messiah_world_actor_attach accepts explicit ordered native active-list arrays;
  updates them and real world actors atomically on success. No guessed registry
  order. Invalid handles/chains/cycles/duplicates/budgets and child chains that
  would be orphaned fail before mutation. Current-player attachment with explicit
 4f89d0>=0 returns-4 because449c70 release is not implemented.
- Native model_orientation_source is a live actor reference token, not a copied
  matrix. update_pose explicitly rejects that pending linked-model path. No
  attached-character rendering or full possession claim. Speech remains owned
  by its original actor and linked speech countdown works after attachment.
- tools/check_attachment.py:8192cases pass against full original4479b0/4465a0/
 441840 WITHOUT hooks, comparing complete actor bytes, list heads, model pointer
  references. Excludes449c70 player-release branch. artifact attachment-oracle.json.
- Fresh host and ASan/UBSan/LeakSanitizer each pass13tests including real world
  attachment/list ownership, error atomicity and linked speech integration.
  OpenOrbis static build passes. artifacts/attachment-{host,asan}-tests.log and
  attachment-ps4-build.log. Existing tested SELF preserved; no new emulator/PKG/
  physicalPS4 run or commit/push. Prior dirty work retained.

Next: linked model+4c orientation evaluation, actual449c70 player release and
44cb possession body/feet/camera/action effects, then connect active-list/frame
scheduling. Attachment is now implemented as a world service but not yet invoked
by the complete possession path or prototype game loop. Full game remains open.

## 2026-11-11: live bound-parent pose evaluation and skinning

User asked to take next step. Implemented explicit attached-model evaluation.

- New messiah_world_actor_evaluate_bound_pose samples prepared animations using
  the live model_orientation_source actor78 matrix (all12floats). Produces owned
  skeletal poses consumable by skinning. No recursive source-binding traversal,
  child-position substitution or action-rotation composition.
- Refactored shared allocation/pose math from ordinary update_pose. Bound
  evaluation does not advance actor phase OR blend countdown, nor apply root
  motion or modify child requested/actual position. Ordinary update_pose still
  refuses attached input to avoid overwriting the reference as461aa2 would.
- Original4699e0 temporarily modifies matrix Y for actor height and restores it
  with float rounding; native publishes restored Y to the source on success.
  Failure remains atomic for parent, child and prior pose allocation.
- Extended tools/check_pose_evaluate.py --attached executes original4479b0 and
  full4699e0 without hooks.1024synthetic cases and396cases over99Bob animations
  PASS; one single-row asset remains unsupported. Reports bound-pose-oracle.json
  and bound-pose-bob-oracle.json. Fresh shared oracle library needed
  collision_math.c along with pose.c/animation.c; initial missing-symbol load
  was corrected before these successful runs.
- End-to-end owned attachment->pose->skin test verifies90degree rotation and live
  parent translation: vertex(1,2,3)->(103,202,299), then(113,202,279). Child clock,
  blend countdown and position stay unchanged. Invalid source, NaN and memory
  failures preserve parent/child/old poses. All13host and13ASan/UBSan/LeakSanitizer
  tests PASS; OpenOrbis static libraries build. Logs bound-pose-{host,asan}-
  tests.log and bound-pose-ps4-build.log.
- No GUI/emulator/PKG/physicalPS4 launch; this is verified pose/vertex data, not
  a visually tested possession scene. Existing tested SELF preserved. No commit/
  push; earlier dirty work remains. git diff --check clean.

Next: actual449c70 player release,44cb possession body/feet/action/camera effects,
and attachment/render frame scheduling. Bound model evaluation now exists;
positive-mode bone attachments and bone overrides remain separate unsupported
paths. Full original frame loop and complete playable possession are not done.


## 2026-11-11 — autonomous playable follow-camera candidate

User requested a small autonomous project plan culminating in a more playable
version. Completed bounded City1 exploration increment, documented in
`docs/PLAYABLE-PROTOTYPE.md`: shared temporal camera follow, immediate expansion
for pose fitting and gradual contraction, bounded target lag, collision after
filtering, respawn snap; shared play_reset synchronizes all query positions and
manual reset clears pending jump. No original camera parity is claimed.

Host13/13 and ASan/UBSan/LSan13/13 pass. Actual PC360-frame demo and native
shadPS4360-tick demo pass: final(-570.757,31,6580.78),1jump,2landings,
0resets,4audio events, framing max0.7771/0clipped. Both loopbacks nonzero.
Airborne PC capture visually inspected. Logs `artifacts/play-follow-*`;
captures `artifacts/play-play-follow-main-final.ppm*`. Native run constrained
to MemoryMax5G/MemorySwapMax0; temporary sink and marker cleaned by harness.

Interactive launch: `./tools/play-prototype.sh`.
Current native SELF `build/gpu-ps4/runtime/eboot.bin`, SHA256
b83cbff878760794f8e9df9b70587c1fc3d11c954a18c4194b51b91fbc8db75e.
Prior tested SELF preserved at
`artifacts/ps4-rollback/0c7c2bbdee577a246712ed97e2459983baec949757a773d9c7fdae676f7b5c09/eboot.bin`.
No PKG/delivery/physical PS4 check, commit or push. Existing unrelated dirty
work preserved. Full possession/combat/AI/scene progression remain unfinished;
next larger gameplay increment must connect original world/action scheduling,
not relabel the attachment/pose helpers as playable possession. Bright scene
surfaces/transparency remain visible rendering limitations.


## 2026-11-11 — camera recenter and focus pause playable increment

Home / SDL right-stick click / native R3 now restores camera behind Bob using
his current facing, pitch15degrees, distance220, clearing the follow filter.
SDL/native input edge tests cover press/hold/release/new press and disconnect.
PC focus loss pauses, clears queued jump and accumulator, and keeps pause until
P/Options; mouse orbit/zoom no longer runs during pause. Demo ignores focus.

Validation:13/13 host,13/13 ASan/UBSan/LSan; virtual SDL controller test PASS.
Actual viewer with a temporary SDL event injector exercised focus loss at
frame30, regain60, P90, Home100: paused at31/61, running at91/101;120frames
and texture readback PASS, zero clipped frames. This is injected-event evidence,
not physical keyboard/controller testing. Log play-recenter-focus-events.log.
Both PC360frames and shadPS4360ticks demos PASS, nonzero audio loopbacks,
4sound events,1jump/2landings/0resets, maxextent0.7771/no clipping. Emulator
bounded to5GiB RAM and no swap. Logs/artifact manifest:artifacts/play-recenter-*.

Current SELF SHA256: 555f7d9f5dd820ac562c5a30790879222522da2e7d38f729490a878a35ca6061. Previous follow-camera
SELF saved under artifacts/ps4-rollback/b83cbff878760794f8e9df9b70587c1fc3d11c954a18c4194b51b91fbc8db75e/eboot.bin.
Launch PC with ./tools/play-prototype.sh. No PKG, physical PS4, commit or push.
Possession/AI/combat/progression and scene transparency remain incomplete.


## 2026-11-11 — initial object draw exclusion; green collision blocks removed

User requested next playable increment. Investigated bright green geometry:
material19 invbox is uniform RGB(0,255,128); affected objects have flag0x8000.
Original main scene rendering at47ae1d checks runtime eligibility0x1000200,
then47ae2e..47ae39 excludes flags0x8008 before483b10/483bb0 drawing. Added
messiah_3dx_mesh_drawable: bounded immutable read of initial object+cc flags,
only the0x8008 exclusion gate. Does NOT implement preceding runtime eligibility,
full visibility/frustum or dynamic script flags. No color/name heuristics.

Both host GL scene display list and native Vulkan vertex count/batches use gate.
All110 City1 mesh descriptors/collision data remain;18objects/125triangles
are not drawn. Native scene+Bob vertices now61911 (previous62286).
Oracle tools/check_scene_draw_gate.py runs original test/jne without hooks:
65536 lower16 combinations with random upper16 PASS. Unit invalid-span tests
and13/13 host +13/13 ASan/UBSan/LSan PASS. PC360frames and shadPS4360ticks
with audio loopbacks PASS; movement endpoint(-570.757,31,6580.78),1jump,
2landings,0resets,4audio events, maxextent0.7771/0clipped unchanged.
Airborne capture inspected:10289 exact green pixels before,0after. Evidence:
artifacts/scene-draw-gate-*, image scene-draw-gate-air.png and PPM snapshots
play-scene-draw-gate-main-final.ppm*. No physical PS4/PKG proof.

Current SELF SHA256: 4ce0d4fa4a37fc493d10d8c32175e7be5ba67a20c77370157c264301ba8f3bf1. Previous candidate retained
at artifacts/ps4-rollback/555f7d9f5dd820ac562c5a30790879222522da2e7d38f729490a878a35ca6061/eboot.bin.
PC launch ./tools/play-prototype.sh. No commit/push. Emulator memory capped5GiB,
no swap; temporary test process/sink/marker cleaned. Collision code untouched.
Remaining: full world/action scheduling, possession/combat/AI/scene progression,
lighting/transparency and dynamic object visibility updates.


## 2026-11-11 — real City1 initialization attempt; inline vector blocker fixed

User explicitly asked to try original City1 start/mission/intro integration.
Found original InitScene2 source under ignored local MessiahScripts/Stages/
scene2.hxx: compiled sub2069/program377. Separate from old Bob actor probes.
Added script_probe --startup sub_id query104_snapshot query105_snapshot;
empty inherited locals + actual CMP globals, explicit snapshots only, unknown
services fail. Current first command was unsupported vector18/sub8; now fixed
in vector.c shared resolver (56bytes, inline24bytes, copies first12 raw bits;
never follows legacy pointer+12). Extended tools/check_vector.py:8192cases
PASS original45a100/44db10, including sub8/local/global/parameter vectors.
13/13 host and13/13 ASan/UBSan/LSan tests PASS, native-ps4 asset lib builds.

Real sub2069 with snapshots0/0 now completes first vector and decodes Bob1439
special startup in S1R4 at angles0,10103,0 (offset6257052), then returns error
because actual player startup/restore/scene activation is absent. Does not
create fake actor or execute later commands; no angle post-write on failure.
Variants1/0 stop Call154 LoadPreloadDB;0/2 reaches sub2091 sound initialization,
stopping Call140. Artifact report explicitly startup_complete:false. Full
start state is not recovered; these are supplied query-result snapshots.

Native camera metadata confirms S1R4 INTRO19+19keys/bounds0..1500 and INTRO2
3+3/bounds0..500. Source intro sequence also needs cop population/animations,
speech, effects and return of player control. Separate pc/intro.mve is
Interplay640x480+stereo44100DPCM; no decoder integration. See documentation in
docs/SCRIPT-RUNTIME.md and artifacts/city1-startup-*,city1-intro-*.
Next implement original InitActor special startup/restore lifecycle before
connecting initialization to playable viewer. Don't substitute normal spawn.
No GUI/PS4 launch needed for this script prerequisite. Current tested SELF
remains4ce0d4fa4a37fc493d10d8c32175e7be5ba67a20c77370157c264301ba8f3bf1.
No commit/push. Existing dirty work retained.


## 2026-11-11 — City1 script-request bridge in playable PC/native prototype

User approved trying the first plan stage. Added play_startup.c/.h to shared
play-model library. Execute real sub2069 fresh-start prefix with explicit
queries104/105=0; owned globals/empty locals. Capture special InitActor and
intentionally stop before execution. Only that exact boundary is accepted.
PlayModel now consumes request.actor_id for model/core lookup and converts its
Y angle to prototype degrees. Both PC and native initial PlayMotion yaw use it.
Bob-only resources are still explicit: other IDs/nonzero X/Z fail. Actual
request1439,angles0/10103/0,offset6257052,one completed vector operation.

This is a useful playable request bridge, NOT full original actor startup.
No original4450e0 registration/player lifecycle, InitActor angle post-write,
preload, mission continuation or intro. Existing scene header spawn and
prototype60-unit offset are retained. Correction: fresh original45ed70 uses
already selected globals71530c/715308 and does not look up inline S1R4;
scene activation is a preceding dependency, not work inside this branch.
Saved-state branch is separate. Diagnostic probe failure message clarified.

Tests:14/14 host,14/14 ASan/UBSan; actual CMP fixture checked on both builds
using test_play_startup media/extracted/app/Messiah.cmp. Changed private-copy
vector angle changes output; unsupported prefix and truncation fail atomically;
original input unchanged. git diff --check clean. OpenOrbis ELF+SELF built.
PC and shadPS4 360tick demos pass movement/audio;1jump,2landings,0resets,
endpoint(-570.757,31,6580.78),4audioevents,framing max0.85/0clipped.
Both logs prove the shared script request was used. Audio loopbacks PASS.
Emulator scope requested MemoryMax5G/MemorySwapMax0, peak1.3G in journal.
Guest finishes PASS and frees resources, then emulator traps in process.cpp291
exit(status0). Thus gameplay demo PASS, emulator clean exit NOT PASS; journal
confirms no core generated. Test marker/sink/process cleaned.

Evidence artifacts/script-startup-report.json,script-startup-*-run.log,
script-startup-native-main-complete-app.log,script-startup-*-loopback.json
and play-script-startup-main-final.ppm snapshots. Runtime SELF SHA256:
5529044e0b4cc5e57e98c3bf01ca71f704e34588a85e75afa5661fb25d25131a.
Previous exact SELF kept in artifacts/ps4-rollback/
4ce0d4fa4a37fc493d10d8c32175e7be5ba67a20c77370157c264301ba8f3bf1/eboot.bin.
No PKG, physical console test, commit or push. Existing dirty work preserved.
PC launch ./tools/play-prototype.sh. Next: implement bounded fresh constructor
and player registration using prepared scene/model resources; then actually
complete InitActor and reach LoadPreloadDB154 without skipping services.
Only then populate original scene actors and drive intro sequence.


## 2026-11-11 — playable Bob gets owned world registration and player selection

User said take next step. PlayModel now owns a fresh1-actor registry, initializes
known constructor stages via spawn_parented with actual captured Bob request,
raw selected3DX spawn, native scene token1/serial0, parent0/matrixNULL. Applies
fresh player gate from445813/445af9: no player and header180 bit2 clear, then
recovered445000 selector. count1/player1/selected1,34 locals, private model
instance, five initialized position snapshots and pending angles0/10103/0.
World position(-570.757,225.087,6310.78), header-derived Y adjustment35.
Both viewer create APIs now pass raw scene spawn before prototype offset60.
Renderer requires valid selected player; scale and initial yaw use actor state.
Destroy world before borrowed model. play_model_player exposes const snapshot.

Scope: constructor snapshot ONLY, not world-driven locomotion/animation.
Visible controller remains prototype; world position does not track movement.
Do not use it for live mission queries. No full4450e0/activation lists/action
scheduler/InitActor post-write/preload continuation/intro yet. Prefix still
stops before InitActor. Next wire original initial action/pose and movement
stages into this owned player, complete missing activation prerequisites,
then continue actual InitActor and Call154 without skipping unknown services.

Tests:15/15 host and15/15 ASan/UBSan; test_play_world media/extracted/app on
both builds checks owned variables/model instances, five spawn snapshots,
selection flags, yaw, two independent worlds and render after first destruction.
Invalid/null/nonfinite inputs fail. PC360frames and shadPS4360ticks PASS,
1jump/2landings/0resets, endpoint(-570.757,31,6580.78),4audioevents,
framing0.85max/0clipped, both audio loopbacks PASS. Logs confirm world registration
on both platforms. shadPS4 still traps at process.cpp291 exit(status0) after
guest PASS; no clean-emulator-exit claim. Scope MemoryMax5368709120,
MemorySwapMax0 verified live, peak760.7M. Test processes/marker/sink cleaned.

Evidence artifacts/world-startup-report.json,world-startup-*-run.log,
world-startup-native-main-complete-app.log,world-startup-*-loopback.json,
play-world-startup-main-final.ppm snapshots. Current runtime SELF SHA256:
2c9518493c3a63a8e9d6021812fc080c472b5de06c4f72a30c9b7f1fa7e241bb.
Previous candidate kept at artifacts/ps4-rollback/
5529044e0b4cc5e57e98c3bf01ca71f704e34588a85e75afa5661fb25d25131a/eboot.bin.
No PKG/physical-console test/commit/push. Existing dirty work preserved.
Launch PC: ./tools/play-prototype.sh. git diff --check passed.


## 2026-11-11 — live prototype player placement and owned pose

User said take next. Added play_model_sync/play_actor_sync: finite validated
collision-center placement and yaw published to selected actor; position0
current,position3 previous changed center, requested_position resolved center,
orientation prototype yaw matrix. First sync or reset-counter change initializes
all five position slots and clears animation phase/blend. Repeated sync is
idempotent for previous-position history. PC/native sync each tick before
animation and each render (handles paused resets without advancing time).

Mesh API no longer accepts external position/yaw. Renderer reads selected actor
position/orientation with explicit prototype30-unit center-to-feet offset.
Actor owns25 local-space pose matrices and evaluated pose state; world destroys
buffer before borrowed model. Prototype clip clock still advances only at60Hz.
No original action/clock/body-coordinate/AI-bone semantics implied. Slots1/2/4
retain initial/reset values. Do not feed prototype local-space bones into
original world-space AI/attachment services. Mission prefix still stops at
InitActor; full activation/action scheduler and preload/intro remain pending.

15/15 host and15/15 ASan/UBSan tests PASS. Actual asset test_play_world on both
builds additionally checks live state->mesh displacement, idempotent history,
invalid center/yaw atomicity, tick-vs-render pose clock, paused reset/all5slots,
blend reset and independent worlds/destruction. PC/native360tick demos PASS:
1jump/2landings/0resets; registered final position and controller both
(-570.757,31,6580.78),25pose nodes,frame6881280; idle220/walk40/air100,
6transitions,framing0.85max/0clipped. Both audio loopbacks PASS,4events.
OpenOrbis SELF SHA25691ee49680d11c80e2b9ebca1772ebf47db715ecb6b8974c42c50ea3c724f63cb.
Prior exact SELF retained at artifacts/ps4-rollback/
2c9518493c3a63a8e9d6021812fc080c472b5de06c4f72a30c9b7f1fa7e241bb/eboot.bin.

Evidence artifacts/world-motion-report.json,world-motion-*-run.log,
world-motion-native-main-complete-app.log,world-motion-*-loopback.json,
play-world-motion-main-final.ppm snapshots. Emulator invoked in systemd scope
with MemoryMax5G/MemorySwapMax0; journal peak756.6M. Known shadPS4 process.cpp291
exit trap after guest PASS/status0 persists, no core generated. Process/marker/
sink cleaned. No PKG/physicalPS4/commit/push. git diff --check clean.
Launch ./tools/play-prototype.sh. Next connect original action preparation and
activation requirements, replacing prototype timing/body conventions before
continuing InitActor and LoadPreloadDB; do not fake missing services as success.


## 2026-11-11 — original initial action resources drive visible idle

User approved tackling action system. PlayModel now builds validated CMP action
index, finds registered actor.current_action (Bob534), prepares through existing
messiah_world_actor_prepare_animation. Owned action record/cache,3groups,
selectedgroup0,51rows,speed52428, skeleton validated. Explicit prototype RNG
words1/2/3; no original boot seed claim. Selected group sequence supplies
PLAY_IDLE, replacing hardcodedBOBNIDL1 lookup. Resources stay owned by world
through mesh/blend lifetime; missing action/resource fails startup.
Selected neutral footheight now-32.4889 (was-34.2969).

Only initial preparation/resource selection connected. Prototype animation
phase remains .5/tick for idle/air and travel-derived walk; serialized speed
is retained but unused. current_action remains534 even during prototype walk/
air visuals. No original SpawnAction transitions, clock, connections, sound
events or complete InitActor/mission/intro. Do not enable action queries or
claim original action-driven gameplay. Next wire real transition requests and
original clock with documented eligibility before attempting mission startup.

15/15 host and15/15 ASan/UBSan PASS; actual asset test_play_world on both adds
initial534,3groups,chosen0/51rows/speed52428, cachedrecord and per-world-resource
ownership checks. Existing reset/pose/mesh tests pass. PC/native360tick demos
PASS,1jump/2landings/0resets,endpoint(-570.757,31,6580.78),25poses,frame196608,
4audioevents,framing0.85max/0clipped, loopbacks PASS. Logs prove action534 and
selected group on both platforms. Native SELF SHA256:
b0429537b05f5daefa8f6d3534241b39757ae62040a67c5f022a7d158bb3adea.
Rollback artifacts/ps4-rollback/
91ee49680d11c80e2b9ebca1772ebf47db715ecb6b8974c42c50ea3c724f63cb/eboot.bin.
Evidence artifacts/initial-action-report.json,initial-action-*-run.log,
initial-action-native-main-complete-app.log,initial-action-*-loopback.json,
play-initial-action-main-final.ppm snapshots. Emulator systemd scope requested
5GiB/no swap, journal peak866.3M. Known process.cpp291 exit trap after guest
PASS/status0 persists, no core generated. Processes/sink/marker cleaned.
No physicalPS4/PKG/commit/push. git diff --check clean. PC ./tools/play-prototype.sh.


## 2026-11-11 — real positive action transitions, clock and blend binding

User said take next. PlayModel now retains CMP action index/archive/RNG and
uses world_actor_spawn_action on changes. Verified local aaid.hxx/bobActions:
idle534,walk553,jump572(TESTFLAP14rows),fall580(BFLYLND5 8rows). Old possession
BJMPBPOS and hardcoded walk/air file loading removed. Prototype selector uses
grounded/travel>.05 plus velocity>0 jump elsefall; API tick now returns status
and takes vertical velocity. Host/native stop on failed action/tick service.
Current_action/previous_action now follow visible mode. Original no-op request
that fails to select requested ID is rejected by bridge.

Clock uses actor.actor_flags/core.flags/events, recovered clock_step then
pose_bind once per60Hz prototype tick; original speed/loop/end flags/firsttick
suppression/blend counts. Render consumes binding without clock/blend advance.
All current/previous group resources remain cached. Initial idle resource is
retained separately for stable neutral foot anchor. Reset requests idle then
clears phase/previous/blend explicitly as prototype teleport. No original
trigger/connection scheduler, physics/rootmotion eligibility or sound dispatch.
Clock constraint-release/endrotation effects reject rather than silently skip.
Transitions can commit before later-stage error; callers stop. InitActor and
mission continuation remain incomplete. Four actions are not full gameplay.

15/15host+15/15ASan/UBSan PASS. Asset test_play_world both builds checks actual
534->553->572->580->534 changes, firsttick suppression, walk speed98304,
1000fall-loop ticks, phase bounds, render invariance, reset and invalid inputs.
PC/native360tick demos PASS,7transitions,220idle/40walk/100air ticks,
1jump/2landings/0resets,endpoint(-570.757,31,6580.78),25poses/frame2883584.
Framing0.817694max/0clipped,4audioevents,both loopbacks PASS.
Current SELF0538c25c6e185300503ba0e1e7b6445b37689b60f365faa1e604c64200902ba2.
Previous candidate retained at artifacts/ps4-rollback/
b0429537b05f5daefa8f6d3534241b39757ae62040a67c5f022a7d158bb3adea/eboot.bin.
Evidence artifacts/action-clock-report.json,action-clock-*-run.log,
action-clock-native-main-complete-app.log,action-clock-*-loopback.json,
play-action-clock-main-final.ppm snapshots. Emulator invoked5GiB/no swap scope,
journal peak921.6M. Known process.cpp291 exit trap after guestPASS/status0
persists; no core generated. Processes/sink/marker cleaned. No physicalPS4,
PKG,commit,push. git diff --check clean. PC ./tools/play-prototype.sh.
Next bridge actual script/trigger action requests and missing activation/
scene services; don't report original timing cadence or full InitActor done.


## 2026-11-11 — real compiled landing script in playable loop

User asked to keep making gameplay closer to original. New play_landing.c/.h
owns decoded original sub2583(Sub_InAirCheckGround),2585(ChangeStateToNormal),
2546(SetCameraNormal) plus CMP-initialized globals. ImmutableCMP borrowed.
Sub2583 called with immediate parameter588(BobTouchDown), actual actor locals.
Query4 horizontal-contact bit0x80000 uses explicit prototype grounded observation;
other bits/queries read actor. Original ceiling flag0x8000000 blocks landing.
State callback uses existing actor state service; camera callbacks store real
properties; SpawnAction calls real cache-backed action588. Lookup only those
three subroutines, budget1000/maxdepth4; unknowns fail, earlier effects retained.
Real source/compiled text checked locally: shared.hxx and Messiah.txt.

PlayModel invokes routine while previous modejump/fall, respects denied landing.
Successful script14ops/5conditions requests588,29rowBRNEND2P, blend5; keeps
landing until original clock end (30ticks inclfirst suppression). Prototype
horizontal-input gate blocks movement during hold, not jump. Pause/reset behavior
retained. Actual script clears airborne state bits and setsnormal/headtrack;
camera clearance100 and pairs stored, existing follow camera still renders.
This is one actor-script branch, not full BobGen/global scheduler/physics,
shared global lifecycle, InitActor completion, mission start or intro.

15/15host+15/15ASan/UBSan PASS. Real-asset test_play_world on both checks nested
script decision/no-ground/ceiling gates, normal-state restoration, camera write,
588selection,29extra clock updates to release movement, thenwalk553. All earlier
ownership/pose/loop/reset tests pass. PC/native360tick demos PASS final.
Initial short demo failed audio4event assertion (only3: landing pause left no
footstep). Extended walking input end150->210, keeping4event requirement.
Native then correctly rejected old270-unit endpoint; expected displacement now
303units(101movingticks*3), exact x/y/z assertion on BOTH backends. Failure logs
retained; no weakened movement/audio assertions in final scenario.
Final endpoint(-570.757,31,6613.78),1jump/2landings/0resets,150idle/50walk/
100air/60landing ticks,8transitions,25poses/frame1127100,4audioevents,
framing0.817694/0clipped; both loopbacksPASS. Logs show original script twice.

Current SELF SHA256766b6cabdda8460e6fc3ab8c190890bd4e6efd51542511dd5f9960490c452756.
Last tested prechange SELF preserved at artifacts/ps4-rollback/
0538c25c6e185300503ba0e1e7b6445b37689b60f365faa1e604c64200902ba2/eboot.bin.
Evidence artifacts/script-landing-report.json,script-landing-verified-*-run.log,
script-landing-verified-native-main-complete-app.log and loopbacks;
play-script-landing-verified-main-final.ppm captures. Earlier script-landing*
failed-run artifacts remain labeled separately. Native scope5GiB/no swap
verified during first native run; final same scoped settings peak759M.
Known emulator process.cpp291 exit trap after guestPASS/status0 persists;
no coregenerated. Test process/sink/marker cleaned. No PKG/physicalPS4/commit/
push. git diff --check clean. PC launch ./tools/play-prototype.sh.
Next extend live original script branches (flight/air control) with real input
and contact observations, or complete missing startup/scene services; don't
pretend isolated globals/camera properties constitute full mission execution.


## 2026-11-11 — remote refinement: playable flap/glide and SetFrame

User is remote until18:30 Europe/Paris and authorized autonomous refinement;
no interactive or physical-console test requested from them during this work.
Original private executable/data remain local. Repo remote verified unchanged.
Worktree was already broadly dirty; no commit/push/PKG.

Implemented type28 SetFrame decoder/service/default world adapter. Original
45b910..45ea56 and44d990 resolver compared with native in8192 cases, full actor
image unchanged except+168; NaN/Inf/integer rounding/wrapping/CallSub included.
New tools/check_set_frame.py and artifacts/set-frame-oracle.json. Callback is
appended to MessiahScriptCalls; clients using hand-written FFI structs must
include current struct fields before attempting this opcode.

play_landing now additionally owns compiled2672(Sub_BobFlapControl), including
Move/query17/SetFrame and by-reference strength writes. play_flap_run stages
outputs and exposes per-tick displacement, not acceleration. Real-asset test
covers195 frame/strength cases, all phase branches and strength clamp.

Playable PC/native adds original579 flap and578 glide resources. New airborne
jump press activates prototype flight, held input after16ticks selects glide;
release10flap ticks grows strength0.3 then falls, glide release falls immediately.
Downward pull initialized from prototype velocity/60, decrement0.1/0.2 from
CharMain defaults; scripted Move Y joins it as world displacement through the
existing collision sweep. Air eligibility/horizontal movement/initial jump/
588landing remain prototype; original actor state scheduler/root motion,
mission globals, glide idle landing and injury gates are not complete.
Compiled script and original animation playback are real; do not call this
full original flight. Reset clears flight; paused loops do not advance it.

15/15 host and15/15 ASan/UBSan tests PASS. Real-asset test_play_world PASS on
both includes held->glide->release->fall->land,10tick release timeout/reset,
phase updates, actual S1R4 ceiling/floor sweep: +5000 stops atY567.99 with
zero vertical velocity, -5000 returnsY31/grounded. Invalid NaN movement leaves
position/motion unchanged. Virtual SDL held-input test PASS host/sanitized.

360tick flight demo PASS PC+shadPS4:1jump/2landings/0resets/grounded,
final(-570.757,31,6703.78),393horizontal units,16flap/22glide ticks,5audioevents,
framing max0.817694/0clipped. Captured wing/glide images inspected locally.
Initial run correctly failed old4event expectation (now5 after extra walking);
final flight expectation is exact5events/393units. Failure artifacts retained.
Ordinary360tick regression PASS PC+shadPS4 unchanged303units/4events and
endpoint(-570.757,31,6613.78). All four loopbacks nonzero/PASS.

Current tested SELF SHA256:
86062847cfe1c572d554e34e13d53713b87d75cae4800c3a1da34f8deefcd7d1
Path build/gpu-ps4/runtime/eboot.bin. Prior tested SELF preserved at
artifacts/ps4-rollback/766b6cabdda8460e6fc3ab8c190890bd4e6efd51542511dd5f9960490c452756/eboot.bin.
Evidence artifacts/flap-report.json,flap-verified-*,flap-regression-*;
play-flap-verified-main-final.ppm.{air,glide}.ppm and final/walk captures.
Both emulator runs used systemd MemoryMax5GiB/MemorySwapMax0; active scope
properties verified on flight run. Known process.cpp291 SIGTRAP after guest
PASS/status0 persists; no claim of clean emulator shutdown. Test processes,
private audio sinks and demo markers cleaned. No physical-console proof.

PC interactive: ./tools/play-prototype.sh. Space/Cross jumps, release+press
in air flaps; keep tapping to strengthen, hold to glide, release to fall.
PC automated: ./tools/play-prototype.sh 360 artifacts/UNIQUE.ppm --flight-demo.
Native /app0/play-flight-demo selects same scenario; remove marker afterward.
Original --demo and /app0/play-demo preserved as separate regression scenario.
Next: recover and integrate original Sub_Jump/DownwardPull and state eligibility,
then full actor/scene startup services. Avoid promoting prototype flight shell
or isolated landing-camera state into completed mission/intro scheduling.


## 2026-11-11 — next bounded step: animation end -> original jump script

User said take one piece at a time. Found concrete blocker preparing Sub_Jump:
clock events are original actor+180 (tools/check_animation_clock.py confirms),
query1 reads actor.core.header_flags, but world/playable clocks used a separate
animation_events word and never published to the script field. Fixed both
adapters to read/write core.header_flags. animation_events is diagnostic only;
world struct layout retained. Other+180 bits preserved. Playable consumes bit8
after script work/before clock, per461879..461891; reset clears it. World pose
update leaves consumption to caller; world_probe already clears after scripts.
Tests verify end query8, consumed query0, stale mirror cannot resurrect event,
other flags preserved, error atomicity and reset clearing. Old exactevents==8
test exposed preserved preexisting header bits; expectation now exact prior|8.

play_landing loads six routines:2583,2585,2546,2672,2641,2637. New play_jump_run
executes actual compiled Sub_Jump2641 and nested Sub_InitFall2637 with Bob's
six parameters(counter,pull,3,0,0,580). Real CMP globals, actual actor queries,
supplied phase, Move and State callbacks; scalar/movement outputs staged,
earlier actor/global effects can remain on error. No new fake query answers.
Tests advance real BobJump572 for15ticks (first increment suppressed), feed
that clock's header into2641, prove held transition StateJump32->Flying4,
no-event remains32, release atcounter3 invokes2637/580 and Falling2. Stationary
minimum hold counter0 producespull13.6 and movement20.6 from real globals.
IMPORTANT: play_jump_run is tested/prepared, not called in live air_step yet;
initial jump physics and flap activation remain the prior prototype controls.
Next integrate original jump eligibility, counter/pull and full movement through
collision; don't discard Move effects or fake missing wall-angle observations.

15/15host+15/15ASan/UBSan PASS; real-asset test_play_world PASS both, with jump
branch, earlier195flap cases and ceiling/floor tests. Final PC flight demo and
PC ordinary regression PASS, native flight demo PASS under verified5GiB RAM/
zero swap cgroup. Native flight endpoint(-570.757,31,6703.78),393horizontal,
1jump/2landings/0resets/grounded,5audioevents,zero clipped frames; PC ordinary
retains303horizontal/4events. All three loopbacks nonzero/PASS.
Current tested SELF SHA256 4c42310f8a8f1927abec0e735fa5838e77b931ad7cb1959950e7d8d647a772d5
(build/gpu-ps4/runtime/eboot.bin). Prior tested86062847 SELF preserved under
artifacts/ps4-rollback/86062847cfe1c572d554e34e13d53713b87d75cae4800c3a1da34f8deefcd7d1/eboot.bin.
Intermediate2cc61a1a build was superseded before native verification.
Evidence artifacts/jump-event-report.json,jump-event-asan-test.log,
jump-event-final-pc-*,animation-event-regression-pc-*,animation-event-native-*.
Earlier animation-event-pc-* covers pre-wrapper event repair only.
Known shadPS4 process.cpp291 exit trap after guestPASS remains. No physical
console/controller test, PKG, commit or push. Existing broad dirty work kept.


## 2026-11-11 — compiled jump movement now drives playable collision

User authorized next step with "kör på". Current live air_step API adds moving
input; SDL/native adapters publish observed horizontal input after landing lock.
Ground press enters PLAY_AIR, seeds CharMain default DownwardPull15/counter0,
clears a prior action's end flag and sets jump state. Ground eligibility and
same-tick entry remain prototype (full2626/animation root motion pending).
Each jump tick executes real2641/2637 via play_jump_run, publishes held0x800 /
no-direction1 bits, and sends actual Move Y to play_step_air. Counter/pull and
original state control continuation/release/end. Jump572 retained through
original animation completion. Held end enters flap strength-1 per BobGen;
subsequent flap/glide handling retained. Released minimum-hold executes2637,
selects580 and zero displacement that tick; ordinary prototype fall gravity
resumes next tick. Zero collision-resolved ascent clears positive pull before
next script tick. Reset clears jump counter too. Full wall-angle publication,
horizontal air dynamics, falling gravity and original ground/jump eligibility
remain pending; do not claim full original physics/mission flow.

New live integration tests cover14,13,12,0 Move sequence after tap/release,
held clock completion -> flap without another press, stationary20.6 first
movement, ceiling velocity feedback, reset. Actual S1R4 simulation fromY31
covers tap/held-moving/held-stationary trajectories: peaks70/136/193, touchdown
ticks24/42/33, one jump/landing, zero resets each. Holding through landing does
not cause repeated jumps. 15/15host+15/15ASan/UBSan PASS; real-asset tests PASS
on both. Evidence artifacts/live-jump-{host,asan}-test.log.

New --jump-demo/native play-jump-demo marker holds tick90..139, exercises full
jump/flap/glide without second press. Existing --flight-demo still presses at
90/102; ordinary --demo taps90. First runs correctly rejected old audio counts:
shorter flight creates more ground steps. Exact expectations now5events/303units
for tap and6events/393units for flight/held; no movement assertions relaxed.
PC all three scenarios PASS, native held PASS; native tap final check recorded
below when complete. No clipping, finalY31/grounded,1jump/2landings/0resets.
PC held screenshot inspected locally; original wing pose visible in scene.

Current built SELF SHA256:
83ce29e45934c4c2a835ac138ce5f5b6730efb6ae6961e9e8460d77c0313d936
Path build/gpu-ps4/runtime/eboot.bin. Prior tested4c42310f preserved at
artifacts/ps4-rollback/4c42310f8a8f1927abec0e735fa5838e77b931ad7cb1959950e7d8d647a772d5/eboot.bin.
Native checks use5GiB/no-swap systemd scopes; held scope verified live.
Known emulator process.cpp291 exit trap after guestPASS/status0 remains.
No PKG/physical console/controller test/commit/push; prior dirty work preserved.


Final check: native tap also PASS with exact303units/5audioevents/Y31,1jump/
2landings/0resets. Both native runs on same83ce29e4 SELF; all five PC/native
loopbacks nonzero/PASS. artifacts/live-jump-report.json collects evidence;
live-jump-{held,tap}-verified-native-main-complete-app.log captures guest gates.
Test markers and private sinks cleaned. PC launch ./tools/play-prototype.sh;
tap Space/Cross for short jump, hold for jump->flap->glide. Next bounded step:
recover original falling/air movement or full ground-entry2626; preserve current
verified candidate before further motion changes.


## 2026-11-11 — first human test: jerks and mirrored text

User home; started PC service messiah-interactive-test on Wayland2/workspace3.
Initial stuck report coincided with paused title; explained P/focus behavior.
User then reported intermittent jerkiness and supplied mirrored EXIT/CIGS
screenshots. User closed first window normally. Captured journal to
artifacts/first-human-play.log:28463frames/7562ticks/28jumps/141landings/7resets,
406animation transitions,24clipped frames, NVIDIA RTX4090; exited normally.
Counts are a diagnostic clue, not proof all landings are false positives.

Raw embedded textures EXIT2 and ATMBOT4 text is correctly oriented. Native
reader supplies EXIT sign atX=-1672 with U increasing along+Z. Camera was RH
screen-right=-Z when looking-X, hence mirrored text. Added shared
play_camera_axes left-handed screen-right: yaw90 ->+Z,yaw180 ->+X, up unchanged.
Host GL and native projection use it; strafe mapping matches it. No UV/pixel
changes. Tests assert6 real EXIT edges project increasing U left-to-right and
real-scene strafe moves right at yaw90/180. Full-scene view now horizontally
corrected; this necessarily also changes the apparent layout of the level.

New play_render.c/.h owns previous/current/sample mesh snapshots. Capture once
per simulation tick, sample vertex positions at accumulator*60 on render frames.
World actor/phase/collision remain current and unmodified by samples. Camera
bounds and Bob drawing use same sampled mesh. Reset discards history, pause
retains fraction; PC focus loss no longer discards accumulator fraction, pause
changes setdt0. Native and SDL adapters share implementation. Up to16.7ms added
presentation latency. Skinning moves from every display refresh to fixed ticks;
render samples reuse output allocation. Diagnostic demos usealpha1 to preserve
fixed-tick endpoint checks; real interactive loop uses fractional sampling.
Also removed forced1ms post-swap sleep on PC when vsync setup succeeds.

Ordinary idle/walk retains locomotion across at most3 slow falling ticks
(velocity-30..0) before entering fall. Physics still advances/collides, real
scripted jumps bypass grace, sustained fall still uses original landing588.
Tests20 transient misses avoid landing lock; sustained fall does not.

15/15host and15/15ASan/UBSan PASS. Real-asset tests PASS both incl145 fractional
mesh samples without actor mutation, reset snap, sign orientation, strafe,
existing jump trajectories and ceiling/floor. PC/native held-jump demos PASS:
393units/Y31/1jump/2landings/0resets/6audioevents,zero clipping. Both loopbacks
PASS. Native scope5GiB/no swap verified; known process.cpp291 exit trap remains.
Evidence artifacts/smooth-mirror-report.json,smooth-mirror-{host,asan}-test.log,
smooth-mirror-final-*; screenshots inspected. Original texture atlas in/tmp only.
Current SELF SHA256 2f328dae72454b3e09fa698333410dee132ce53f6efe483d0a3d7b950d45bbb7; host SHA256 70980b4079fb14c879253de69aa46aae8a23747cb16362ed0da7b74210ca3c2b.
Prior user-tested host and83ce29e4 SELF preserved under artifacts/pre-smooth-mirror/
by full SHA256. No PKG/physical console/commit/push. Broad dirty work preserved.

Launched new interactive user service messiah-smooth-interactive with exact new
host binary,5GiB/no swap and Wayland2. Leave it running for user's retest; do not
kill unrelated windows. Logs: journalctl --user -u messiah-smooth-interactive.
Actual perceived smoothness and texture readability need user confirmation;
do not call all jitter fixed. Existing tight-space camera collisions may still
clip; full original motion/mission/intro remains unfinished. Optional async
question about where jerks occur was sent; screenshots steered texture task.


## 2026-11-11 — user accepts improvement and authorizes commit/push

User says the new version is better and explicitly requests commit/push plus
next-step recommendation. This is human PC acceptance of the improvement,
not a claim every movement issue is solved or physical PS4 validation.
Current milestone includes the accumulated source/test/docs changes since
e69dc2a: sound ownership/services, actor attachment/startup/placement, original
jump/flap/landing routines, camera/input fixes and render interpolation.
Private media, artifacts, build outputs and local tool environments stay ignored.
Final precommit host15/15 and real-asset test pass; sanitizer suite checked too.

Recommended next bounded step: complete the actual City1 InitActor path for Bob
so sub2069 can continue instead of the current captured-request stop. Inspect
preload/scene activation and constructor post-writes; fail on unsupported next
services rather than inventing success. Then add one real NPC/trigger and a
short playable mission flow. Intro follows once startup/actors/camera sequencing
have real ownership/lifecycle. Keep current user-accepted binaries as rollback.
Do not begin broad new engine work merely because the user asked what is next.
