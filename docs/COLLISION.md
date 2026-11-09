# Collision investigation and native broad phase

Evidence is for local MessiahD3D.exe SHA-256
`4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1`.
Original files, executable, disassembly and result JSON stay local.

The runtime can decode the original sphere trees and collect collision
candidates. It cannot yet intersect their polygons or simulate actors.

## Tree format and loading

Original reader `0x41dd80` reads the byte block sized by 3DX header u32 +44.
This block follows geometry and the preceding opaque block sized by header
u32 +40. It contains one scene tree, then one tree for each non-shared object,
in object order. Each tree is u32 node count followed by 24-byte nodes:

| Offset | Field |
| --- | --- |
| 0,4,8 | float center X,Y,Z |
| 12 | float radius |
| 16 | u32 left child index, or zero for a leaf |
| 20 | u32 right child index for internal nodes; low u16 leaf ID otherwise |

Original relocation `0x41dd40` converts child indices to pointers by multiplying
by 24 and adding the node-array base. Root is node zero. The object tree is
assigned to geometry descriptor +0x10 at `0x41de03`; the collision caller
retrieves it through object +0xdc at `0x428f28`.

`messiah_collision_tree_load` decodes into caller-owned indexed nodes without
mutating source bytes or importing serialized pointers. It checks block length,
finite nonnegative spheres and child bounds. Zero left becomes `SIZE_MAX` in
the native representation, allowing native index zero to remain representable
as a child. The loader does not certify acyclicity; traversal has an explicit
node budget and bounded caller-owned stack. Failure never claims a full result.

## Candidate traversal

Original `0x428ca0` tests `(node.radius + query.radius)^2 > distance^2` with
x87 intermediates, visits left before right, and appends leaf u16 IDs. Tangency
is excluded. Query sphere resides at globals +0x5b1920 (radius) and +0x5b1924
(center). `messiah_collision_candidates` follows this order and arithmetic,
using long double intermediates and no recursive C calls. Capacity/budget
failure returns the valid output prefix count. Invalid visited nodes fail.

The bounded x86 differential oracle passes 1,036 queries and 1,398 candidate
IDs, including tangency, adjacent float values, subnormals, extreme radii and
random binary trees. Entire candidate lists match in order. A separate original
asset audit passes all 319 files: 13,878 trees, 532,176 nodes, 273,027 leaves.
Every node is reachable exactly once in this corpus. Native queries with a
covering sphere return the exact depth-first leaf list for all 13,878 trees.
This real-data audit is structural/native verification; the x86 comparison
uses synthetic trees, not loaded full original scenes.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision_tree.c -o build/native-host/libcollision-tree-compare.so
.tools/vm-oracle/bin/python tools/check_collision_tree.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-tree-compare.so
python tools/audit_collision_trees.py media/extracted/app/pc/3dxprj \
  build/native-host/libcollision-tree-compare.so
```

Six ASan/UBSan native tests and OpenOrbis static archive compilation pass.
No PS4 executable/package/physical-console evidence is implied.

## Contact and material producer evidence

Actor processing calls `0x42b0d0`, which wraps `0x42a270`. The latter clears
material accumulator global `0x5b1990` at entry (`0x42a30e`). On a hit it ORs
an object's u16 +2 into the high half (`0x42a670`) and the selected record's
u16 +0x28 into the low half (`0x42a704`). If the selected object at global
`0x5b19c4` has nonzero +0xe4, it adds bit 0x400. These are observed field
operations; semantic names for all flags remain unverified. Actor +0x1cc
receives the accumulator at `0x461dc8`/`0x4628e3`.

Candidate traversal is used by `0x428d40`, called from `0x429760` and the
collision wrapper. After candidate selection, paths call `0x4279f0`,
`0x428140` and `0x428260`. Next identify how leaf IDs select triangle/quad
records and implement the actual contact tests, normal and time-of-impact
updates. Do not treat broad-phase candidates as contacts or populate script
queries from guessed no-contact state. Actor/world setup and movement remain
required before enabling these services in the script probe.

## Resolved candidate geometry

Original `0x429010` reads a candidate u16, compares it to geometry descriptor
+4 (triangle count), and uses triangle stride 55 when below that count. At
`0x429290` it subtracts triangle count and uses quad stride 68 otherwise.
Triangle indices are u16 at +0/+2/+4; quad adds +6. The triangle's stored normal
is copied from +43/+47/+51 (`0x429072`) and its signed material reference is
+39 (`0x429284`). Quads use normal +56/+60/+64 and material +52; the full
68-byte record is copied at `0x4292a8`. Triangle preparation sets the fourth
index to 0xffff internally; the new API instead exposes an explicit corner
count and zeroes its unused output corner.

`messiah_3dx_collision_polygon` resolves these leaf IDs into bounded local-space
vertices, stored normal and material reference. It preserves original normal
values without renormalizing or reconstructing from vertices. Nonfinite normal
or vertex data and invalid IDs fail without modifying the output. This is not
a world-space contact: original preparation either adds translation directly
(object flag 0x200000) or calls position/vector transform routines 0x467080 /
0x467020. Those collision transforms still need original/native verification.

`messiah_3dx_collision_tree` exposes the original tree span from a validated
3DX view (ordinal zero for scene, mesh+1 for object), for the existing bounded
tree loader. No public structure layout changed. It checks section and tree
lengths; node validation remains the tree loader's job.

Full real-data verification passes all 319 scenes: 13,559 scene leaves resolve
to object indices, and 259,468 object leaves resolve to 190,341 triangles plus
69,127 quads. Native local vertices, indices, material references and stored
normals match an independent Python extraction for every leaf. Native ASan/
UBSan accessor traversal also passes all 319 files. Six synthetic native tests
pass, including truncated tree spans, invalid IDs and unchanged output on
nonfinite-normal errors; PS4 static archive compilation passes.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/mesh3dx.c -o build/native-host/libcollision-polygons-compare.so
python tools/check_collision_polygons.py media/extracted/app/pc/3dxprj \
  build/native-host/libcollision-polygons-compare.so
build/native-host/test_native_3dx media/extracted/app/pc/3dxprj/*.3dx
```

Contact test entry `0x428140` takes query state, object, polygon metadata,
prepared vertices and normal. It computes plane-relative distances using query
+0x14/+0x18/+0x1c and +0x20/+0x24/+0x28, compares against query +0x48, then
passes float-rounded distances to `0x427b90`. The other mode at `0x4279f0`
uses vertex state from query +0x7c/+0x80/+0x84/+0x8c. These are next tracing
targets, not yet implemented contact semantics. Current tests do not establish
collision response, actor movement, script execution on a real scene or PS4
playability.

## One-sided plane gate

`messiah_collision_plane_gate` implements the decision in original `0x428140`
up to its call to `0x427b90`. Inputs are start/end positions, first polygon
vertex, stored normal and the query scalar at +0x48 (used as radius). They must
already be in the same coordinate space; the function does not transform them.

Plane offset is evaluated as `-nx*vx - ny*vy - nz*vz` with extended
intermediates. Start distance sums products in Z,Y,X order and adds the extended
offset. End distance uses the same product order but adds the offset after its
original double store. The gate accepts `start_distance >= radius` and
`end_distance < radius`. The start comparison is inclusive; the end comparison
is strict. Accepted distances are rounded to float as original outgoing
arguments, with end distance first staged through double. This staging matters
for cancellation cases. Normal is neither reconstructed nor normalized.

Returns 1 with the two distances on acceptance, 0 on rejection, -1 for invalid
(nonfinite or unrepresentable output) inputs. Rejection/error preserve output.
A gate acceptance only means crossing the infinite offset plane; it is not
proof of contact with a finite triangle/quad.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision_math.c -lm -o build/native-host/libcollision-plane-compare.so
.tools/vm-oracle/bin/python tools/check_collision_plane.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-plane-compare.so
```

11,048 original/native cases pass, including equality boundaries, varying
scales and cancellation: 2,149 accepted cases have byte-identical forwarded
float distances; rejected cases preserve output. The oracle executes original
`0x428140` and stops at entry to `0x427b90`, reading its actual arguments. It
intentionally does not substitute a fake containment/contact result. Native
sanitizer tests additionally verify nonfinite and output-overflow rejection.
Six native tests and the PS4 static archive build pass.

Next inside `0x427b90`: fraction is `(d0-radius)/((d0-radius)-(d1-radius))`,
retained extended then stored double. It requires query +4 > fraction and
fraction >= query +8. Query +0x38 scales the fraction for the candidate point;
point is start (+0x14) plus vector (+0x2c) times that scaled fraction, float
stored, then radius times normal is subtracted and float stored again. At
`0x427c72` the candidate point is available on stack +0x10. The subsequent
polygon containment path builds a basis using `0x420040` and `0x420150`, and
uses `0x4279b0`. Success updates query +4, +0x0c and normal +0x64, plus contact
globals. These steps and alternate edge/contact modes remain unimplemented.

## Candidate fraction and contact point

`messiah_collision_candidate` now implements the prefix of `0x427b90` through
`0x427c72`. It accepts the float distances from the plane gate, radius, explicit
lower/upper fraction limits, scale, start, direction and normal. It does not
invent query defaults or assume a normalized direction. Radius is subtracted
from each distance before forming the denominator, preserving original order.
The upper limit compares against the extended fraction; the inclusive lower
limit compares against the double-stored fraction. Position uses the extended
fraction times scale, then each coordinate is float-stored before subtracting
radius times normal and storing again. Returned fraction is double.

Return 1 supplies a candidate, 0 rejects it (including zero denominator), and
-1 rejects nonfinite input or unrepresentable output. Output remains unchanged
unless accepted. A candidate remains an infinite-plane result until polygon
containment and contact-state updates succeed.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision_math.c -lm -o build/native-host/libcollision-candidate-compare.so
.tools/vm-oracle/bin/python tools/check_collision_candidate.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-candidate-compare.so
```

10,030 bounded original/native comparisons pass. All 4,890 accepted candidates
have byte-identical double fractions and float contact points. The oracle stops
original execution at `0x427c72`, before reading polygon vertices, and checks
ordinary returns for rejected candidates. It does not stub a successful
containment result. Synthetic sanitizer cases additionally cover inclusive/
exclusive limits, parallel distances, output overflow and unchanged output.
Six native tests and PS4 static archive compilation pass. Next implement the
basis and polygon containment following this verified prefix.

## Face containment

`messiah_collision_contains` implements polygon containment following the
candidate-point prefix. It subtracts vertex zero (float stores), normalizes
edge v1-v0 using original 3D normalization order, takes its cross product with
the supplied normal, normalizes that axis, and projects the relative vertices
and point into this basis. Projection sums Z,Y,X and stores floats. It then
evaluates original oriented edge expression from `0x4279b0`, preserving its
extended arithmetic order. Each edge must be at least the original float
constant -0.09f (VA 0x807cbc through 0x807ccc); this is a signed edge-expression
tolerance, not a universal world-distance margin.

Triangle tests run edges 0->1, 1->2, 2->0; quads additionally use vertex 3.
Winding and supplied normal are preserved. Degenerate zero edges/zero normals
retain original behavior and can accept points; callers must not interpret
this as geometry validation. Input points are expected to come from the plane
candidate routine: containment alone does not reject off-plane points.

Return 1 supplies ordered double edge values, with unused fourth value zero
for triangles; 0 rejects the face and -1 rejects invalid/unrepresentable data.
Rejected output is unchanged. Native containment does not yet perform original
query/global contact writeback, material lookup or actor response.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision_math.c -lm -o build/native-host/libcollision-contains-compare.so
.tools/vm-oracle/bin/python tools/check_collision_contains.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-contains-compare.so
```

All 4,196 comparisons pass, including 408 accepted faces. The oracle executes
the entire original `0x427b90` without hooks, with radius/scale zero and
start=target point so the verified candidate prefix yields that exact point.
Native acceptance matches original return value, and edge values rounded to
float match the original contact globals. Original fraction writeback is also
checked. Inputs cover triangles/quads, both windings, boundary tolerance,
arbitrary orientations and degenerate cases. This is synthetic face testing,
not original-scene gameplay or complete sphere-edge collision verification.
Six native sanitizer tests and PS4 static archive compilation pass.

Next compose plane gate, candidate and containment with explicit query/contact
state, verify the full moving-sphere face path and connect transformed real
scene geometry. Original success stores fraction to query +4, zero to +0xc,
normal to +0x64, metadata (68 bytes) to global 0x5b67f0 and object pointer to
0x5b67ec. Contact mode is 3/4 at 0x5b6834 and edge values start at 0x5b6838.
The fourth edge global remains unchanged for triangles. These lifecycle details
must be preserved when implementing state update; edge/vertex-contact path
0x428260 and response 0x42a270 remain separate required work.

## Composed moving face path and contact state

`messiah_collision_face` composes the verified plane gate, candidate fraction/
point and containment into the original `0x428140 -> 0x427b90` face path. Its
caller-owned `MessiahCollisionSweep` carries start/end/direction, radius, scale,
lower/upper fractions, response marker and previous normal. On a hit it stores
the double fraction as float upper bound, clears the marker (original +0xc),
and copies the supplied normal. Miss/error leaves both sweep and face states
unchanged; narrowing the upper bound naturally retains the closest hit.

`MessiahCollisionFace` replaces pointer globals with caller-owned object tokens,
68-byte runtime polygon metadata, corner count and four float edge values.
The fourth edge remains unchanged for triangle hits. The special-object token
only changes when the caller supplies original object +0xe4 presence; otherwise
it preserves previous state. Metadata must carry the original triangle sentinel
0xffff at +6 or a non-sentinel quad index. Callers must prepare the runtime
68-byte record; a serialized 55-byte triangle is not a valid argument.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision_math.c native/src/collision_face.c -lm \
  -o build/native-host/libcollision-face-compare.so
.tools/vm-oracle/bin/python tools/check_collision_face.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-face-compare.so
```

All 4,000 moving-face comparisons pass, including 202 triangle and 454 quad
hits. The oracle executes original `0x428140` and its complete contact routine
without hooks. It compares return status, all 256 query bytes (mapping native
writes into the initial original snapshot), and all 96 bytes from contact
global 0x5b67ec through 0x5b684b, including unchanged fields, metadata, corners,
edges and special-object token. Synthetic geometry includes arbitrary face
orientation, reversed winding/motion, radius variation and fraction cutoffs.
These tests verify composed face math/state, not an actor/world simulation.

Six native sanitizer tests pass, including closer/equal/farther hit sequences,
quad-to-triangle transitions and retained fourth edge/special-object state.
PS4 static archive builds. Next prepare original collision transforms and
runtime polygon metadata from decoded 3DX, then query real scene geometry.
Edge/vertex-contact mode 0x428260 and the surrounding response loop remain
required before this can replace full actor collision processing.

## Initial object collision transforms

`messiah_collision_transform` implements original vector `0x467020` and point
`0x467080` transforms with Z,Y,X extended product accumulation, optional
translation, then float storage. Matrix layout is the original nine floats
followed by three translation floats. Normals use the vector path without
translation or renormalization. Finite/representable results are required;
errors preserve output. Native in-place use is supported via a temporary,
while the original oracle uses separate input/output storage.

`messiah_3dx_collision_prepare` resolves a leaf and prepares its vertices and
normal from the serialized initial object record. Original flag 0x200000 at
object +0xcc selects translation-only position +0x10 with unchanged normal.
Otherwise it uses the twelve-float affine transform at object +0x30 (including
translation at +0x54). This follows preparation in `0x428d40`; it is not a
runtime moving-object pose service. In the supplied corpus, matrix translation
matches the separate position field for all 2,920 matrix-path objects; 10,639
objects use the translation-only path.

`MessiahMesh` now appends `object_offset`. Its size changed: native clients and
ctypes bridges must be rebuilt together. `tools/native_assets.py` is updated,
and the native host viewer was rebuilt. Existing render transform behavior
was not changed; this entry point prepares collision geometry separately.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/mesh3dx.c native/src/collision_math.c native/src/collision_geometry.c \
  -lm -o build/native-host/libcollision-transforms-compare.so
.tools/vm-oracle/bin/python tools/check_collision_transforms.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-transforms-compare.so \
  media/extracted/app/pc/3dxprj
```

4,000 synthetic vector/point comparisons match original float output bytes.
Real-data preparation compares the first/last polygon of every nonempty object
across all 319 files: 25,257 polygons pass. Matrix vertices/normals are compared
to original routine execution; translation-only vertices to exact float
addition and unchanged normals. This is not a full original scene-loader run.
Separately, all 259,468 original polygons pass native sanitizer preparation.
Six native tests and OpenOrbis static archive compilation pass. The full native/
Python 3DX geometry/resource regression also passes after the ABI change.

Next construct runtime polygon metadata and run face sweeps against these
prepared real polygons, retaining original candidate/material filtering order.
Moving-object transforms, edge/vertex contacts and actor response are still
required. No PS4 executable/package or console verification exists yet.

## Direct original-scene face entry point

`messiah_scene_face` (header `messiah_scene_collision.h`) accepts an opened
3DX view, mesh index, object-tree leaf, caller-owned object token and explicit
sweep/contact state. It resolves/prepares original geometry and invokes the
composed native face path. This tests one face at the serialized initial pose;
it does not imply scene traversal, material filtering or actor movement.

Quad metadata is the original 68-byte polygon record. Original triangle
preparation only initializes the three indices, fourth-index sentinel and local
normal in its 68-byte stack record. The new entry point zero-initializes other
bytes instead of reproducing uninitialized stack data. Known fields preserve
original values. The face material reference remains available through the
polygon accessor; this entry point does not silently apply a guessed material
policy. Serialized object +0xe4 is interpreted only as presence/absence for the
verified special-object contact update, never dereferenced.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/mesh3dx.c native/src/collision_math.c native/src/collision_geometry.c \
  native/src/collision_face.c native/src/collision_scene.c native/src/collision.c \
  native/src/collision_tree.c -lm \
  -o build/native-host/libscene-face-compare.so
.tools/vm-oracle/bin/python tools/check_scene_faces.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libscene-face-compare.so \
  media/extracted/app/pc/3dxprj
```

The real-data oracle exercises the native entry point directly for first/last
polygons in every nonempty object: 25,257 polygons, 50,514 forward/reverse center
sweeps across all 319 files. Original `0x428140/0x427b90` executes without hooks
on the same prepared geometry; hit result, query state and contact state match
exactly for every case, including 25,154 hits (12,476 triangle, 12,678 quad).
Triangle unspecified metadata bytes are filled identically for both runtimes;
this does not prove those bytes had defined values in original gameplay.
Original scene loading and material filtering are outside this comparison.

The existing 4,000 synthetic face cases still pass after refactoring the oracle
to share its query/state comparison. Native sanitizer traversal now invokes
`messiah_scene_face` for every original polygon (259,468 total), in addition to
checking isolated synthetic hits, repeated-hit rejection and invalid-leaf
output preservation. Six native tests and PS4 static archive compilation pass.

Next resolve material-property access and its pre-contact filter inside
`0x428d40`, then connect scene/object candidate traversal with these face tests.
The alternate edge/vertex contact path `0x428260`, movement response loop and
runtime moving-object poses remain necessary for actual gameplay collision.

## Material property transfer and pre-contact filtering

Original texture-to-runtime material initialization `0x471910` copies the
56-byte source descriptor's u16 +0x1e to runtime material u16 +0x28 at
`0x471992/0x471996`. Runtime material records are 50 bytes; `0x4895d0` performs
signed-i16 indexing into global base 0x714518. Scene registration remaps local
polygon texture indices through descriptor +0x34 (`0x47cce1` onward); local and
runtime/global indices must not be treated as interchangeable.

The filter at `0x429538` skips absent material pointers. Otherwise it skips a
polygon only when properties bit 0x2 is set AND query i32 +0 is zero AND caller
mode byte (stack +0x10c) is zero. `messiah_collision_material_allows` implements
that predicate for already-resolved property words. The meaning of every flag
and mode is not yet named; no speculative solid/transparent classification is
used. Missing properties are not replaced with zero.

`MessiahTexture.properties` and both native/Python readers now expose initial
source u16 +30. Texture structure size changed; rebuild native/ctypes clients
together. The host viewer was rebuilt and the Python bridge updated. All 319
files retain identical geometry/resources, including the new property field.
The supplied corpus has 8,330 texture descriptors, 121 with bit 0x2 set.

`messiah_scene_material_face` applies the predicate using local initial texture
properties, then the existing native face path. It takes explicit query kind
and mode; filtered faces leave sweep/contact state unchanged, and missing or
out-of-range materials fail. It does not reproduce runtime texture-name
registration, script-driven property changes or global material remapping.
Those remain runtime services; this entry point is deliberately scoped to
serialized initial scene state.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision.c -o build/native-host/libcollision-material-compare.so
.tools/vm-oracle/bin/python tools/check_collision_material.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-material-compare.so
```

The oracle executes 1,005 original initialization prefixes through the property
copy and 9,045 original filter cases, including the real lookup call. All pass;
it stops at the accept/next-candidate boundaries, before contact testing.
Native integration tests cover a filtered hit, query-kind/mode overrides and
unchanged state. Six native sanitizer tests, 41 Python tests, full 319-file
native/Python regression, PS4 static archive and host viewer builds pass.
Next connect candidate traversal to the filtered initial-scene face entry,
then resolve runtime registration/mutation and edge/vertex response paths.

## Bounded object candidate integration

`messiah_scene_object_faces` now loads a selected object's original sphere tree,
collects candidate IDs in original traversal order, applies initial material
properties and runs face tests while retaining the nearest hit. The caller
provides an explicit object-local query sphere and world-space sweep; the API
does not guess an inverse transform or claim to construct a correct covering
sphere. Native workspace arrays for nodes, traversal stack and candidate IDs
are caller-owned. Traversal and face-count budgets are explicit hard limits.

Sweep/contact changes are tentative until the entire selected candidate list
succeeds. Capacity/budget/invalid-leaf failures leave both caller states
unchanged, while scratch arrays may change. Return 1 means a face hit, 0 no
face hit, -1 invalid data and -2 insufficient capacity/budget. This is an object
query, not scene-level object selection, moving-object state or sphere-edge
collision. Original body-level object filters are not silently inferred.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/mesh3dx.c native/src/collision.c native/src/collision_math.c \
  native/src/collision_tree.c native/src/collision_geometry.c \
  native/src/collision_face.c native/src/collision_scene.c -lm \
  -o build/native-host/libscene-object-compare.so
python tools/check_scene_object_faces.py media/extracted/app/pc/3dxprj \
  build/native-host/libscene-object-compare.so
```

All 27,118 queries across all 13,559 objects in 319 files pass integration
comparison: 311,008 candidates, 2,646 material-filtered entries and 26,420
queries with face hits. Each object uses a local sphere near the first face
and a covering sphere. The reference independently reads serialized nodes,
traverses in left-first order and applies the property predicate, then uses
previously verified native leaf tests. Final sweep/contact bytes and hit status
match the combined API. This is integration evidence, not a new end-to-end
original-world differential test; prior original oracles cover individual
traversal, filtering and face services.

Six native ASan/UBSan tests pass, including node/face budgets, invalid leaf,
repeated equal-hit rejection and state preservation. PS4 static archive builds.
Next trace original covering-sphere construction and scene object selection,
then integrate edge/vertex contacts and the actor response loop. No executable
PS4 package or physical-console verification is claimed.

### Motion broad-phase sphere and scene dispatch

The response loop constructs its world-space broad-phase sphere at
`0x42a48e..0x42a4f6`. Query base is `0x5b1930`: start is +0x14,
provided direction +0x2c, scale +0x38, body radius +0x48, sphere center
+0x4c and sphere radius +0x58. The executable's constant at `0x807de8`
is float 0.5. It retains `half = scale * 0.5` in x87 extended precision,
computes each `center[i] = float(direction[i] * half + start[i])`, and
`radius = float(half + body_radius)`. It does not average stored endpoints
or compute a Euclidean distance in this block. Correct covering behavior
therefore depends on the caller's direction/scale convention.

`messiah_collision_motion_sphere` reproduces these operations with explicit
inputs and atomic output. Invalid pointers, nonfinite inputs, negative scale
or body radius, and unrepresentable float outputs return -1. Zero motion is
accepted; in-place center/start is supported. This API does not yet initialize
an actor or connect the response loop.

`tools/check_collision_motion_sphere.py` executes the original construction
block without replacing its instructions and compares all sixteen output
bytes against native code: 5,003 cases pass. Evidence is local at
`artifacts/collision-motion-sphere-oracle.json`. A short 100ms emulator timeout
once expired; the checker now allows one second while retaining a strict
100-instruction bound (the block is straight-line code).

Static inspection of scene dispatch `0x429760` shows a further ordering rule:
after tree traversal `0x428ca0`, it consumes the candidate array **backwards**
(`0x429843` loads index count-1). It selects 248-byte object records from scene
+0x3c, skips objects whose flags at +0xcc contain `0x4200`, then calls
`0x428d40`. Its optional bookkeeping mode allocates/populates additional
records; that behavior is not implemented. This is disassembly evidence,
not yet a differential test of scene dispatch. Preserve reverse object order
when adding scene-wide queries; tree leaf order itself remains left-first.

Next implement and compare this scene selection, recover world-to-object
sphere transformation, and connect object-face searches. Edge/vertex contacts,
response, dynamic actors and material mutation remain necessary for gameplay.

### World-to-object query sphere

`messiah_3dx_collision_local_sphere` implements the original block
`0x428e38..0x428f19` using the serialized initial pose. Both branches first
subtract object position (+0x10) from the world center, storing each relative
component as float. If object flags +0xcc contain 0x200000, that is the output.
Otherwise original `0x4204b0` multiplies by the transpose of the orientation
used by the forward transform: each output uses one contiguous matrix row at
+0x30, accumulating z, y, x in extended precision and storing float. Radius
is copied unchanged. This is not a general matrix inverse or a radius scaling
operation, even if a supplied matrix is not orthonormal. Matrix translation
at +0x54 is not used in this conversion; object position is.

The native function uses explicit outputs, preserves them on error, bounds
checks the 248-byte object record, and rejects nonfinite/unrepresentable
results and negative radius. It does not mutate serialized data or follow
original runtime pointers. Moving poses still require a runtime object model.

`tools/check_collision_local_sphere.py` executes the actual original block,
including its original 0x4204b0 call, without replacing its arithmetic. Two
queries per object (at object position and a random displacement) compare all
sixteen output bytes. All 27,118 queries over 13,559 objects / 319 files pass:
10,639 translation-only objects and 2,920 matrix objects. Evidence:
`artifacts/collision-local-sphere-oracle.json` (ignored/local). Native sanitizer
tests cover both branches and unchanged outputs on malformed input. All six
native tests and the PS4 static library build pass.

The next integration is scene-level candidate traversal in reverse order,
object flag filtering, this local sphere conversion, and existing object-face
queries. These component comparisons do not establish end-to-end movement,
edge/vertex contacts, or actor collision response.

### Initial-pose scene face integration

`messiah_scene_faces` now composes scene tree traversal, reverse candidate
consumption, exclusion of objects with flags&0x4200, original local sphere
conversion, object tree traversal, material filtering and closest face hits.
Contact object tokens are mesh index+1 (zero remains available for no object).
The caller supplies an explicit covering world sphere and world-space sweep.
Two disjoint caller-owned workspaces retain scene candidates while each object
query reuses scratch storage. Node budget is per traversal, face budget per
object, and object budget bounds the scene candidate list. Thus worst-case
work remains bounded by explicit nested limits; these are not one shared
instruction budget. Return values and atomic sweep/contact behavior match
object queries: 1 hit, 0 no face hit, -1 invalid, -2 capacity/budget.

`tools/check_scene_faces_integration.py` independently decodes/traverses the
serialized scene tree and applies reverse object dispatch/flag filtering,
then uses previously verified local sphere/object queries as its reference.
Across all 319 files, 1,270 localized/covering queries pass, including 1,174
hits, 31,198 object candidates and 4,907 excluded objects. Evidence:
`artifacts/scene-faces-integration.json`. This verifies native composition;
it does not execute original scene dispatch or actor response. Six native
sanitizer tests cover the new path, object/face budget errors, flag exclusion,
invalid object IDs and unchanged failure state. PS4 archive builds.

This entry point still uses serialized initial poses/materials and only face
contacts. It must not be used as evidence of complete actor movement: edge/
vertex path 0x428260, response 0x42a270, runtime poses and actor initialization
remain outstanding. Next verify original scene dispatch and integrate the
edge/vertex contact path before connecting real actor collision response.

### Executed edge/vertex contract (native implementation pending)

`tools/probe_collision_edges.py` now executes complete original `0x428260`
with a synthetic quad and explicit query/global state. Code hooks only record
which successful branch ran; they do not replace instructions or calls. Eleven
fixtures cover vertex/edge hits, face interior, complete miss, tangency, upper
and lower bounds, special-object presence and mismatched global/query scale.
All assertions pass; local evidence is `artifacts/collision-edges-probe.json`.
This is research evidence, not a native differential comparison or gameplay.

For a quad spanning (0,0,0)..(2,2,0), a radius-0.5 sphere moving from z=-2 to
z=2 at x=y=-0.2 produces a vertex hit at fraction 0.39692235, while x=1,
y=-0.2 produces an edge hit at 0.38543561. These agree with analytic contact
times within 1e-7. The face-interior trajectory x=y=1 produces no hit in this
routine (face testing is separate). Edge tangency at y=-0.5 is rejected.
Both hits set query +0x0c to 1, update +4 fraction and +0x64 normal. The
fixtures show no writes to other query fields or face object/metadata/edges.

Important differences from the face path, verified by execution:

- Setting query lower bound +8 to 0.9 does not reject either observed hit at
  approximately 0.4. Do not reuse the face candidate lower-bound predicate.
- Vertex success updates global special-object pointer 0x5b6848 when object
  +0xe4 is nonzero. The edge success fixture leaves it untouched even when
  +0xe4 is nonzero. Neither branch sets the main face object/metadata here.
- Vertex normal reconstruction uses GLOBAL scale 0x5b1968 (instruction
  0x428605); edge reconstruction uses query +0x38 (0x428aa9). Changing global
  scale from 4 to 1 while keeping query scale 4 leaves vertex fraction intact
  but changes its normal z from -0.82462114 to -3.2061553. The edge result
  remains byte-identical. Thus a native translation needs explicit access to
  this response-loop scale, or proof that a higher-level invariant equates
  them. Silently substituting query scale would lose original behavior.

Disassembly structure: args are query, object, metadata, four prepared vertex
pointers, normal. It iterates vertex indices and their following edge; 0xffff
fourth metadata index wraps triangle edge 2->0. Vertex broad phase compares
vertex distance from query sphere +0x4c against radius +0x58. Vertex roots
start at 0x4283b0; successful vertex state writes start 0x4285de. Edge work
starts 0x4286c3, normalizes edge with 0x420040 and builds a projection using
provided normal; successful edge writes include 0x428aa9. The full routine
and helpers execute successfully in the probe with a 20,000-instruction cap.

Next translate both root/projection branches preserving intermediate stores,
strict root limits, per-branch state writes and scale dependency. Extend the
probe into a native comparison before replacing the scene face-only path.

### Native vertex root selection

`messiah_collision_vertex_time` translates the root-selection block
0x4284dd..0x4285de (including fallback 0x428c60). It accepts the already stored
double quadratic coefficient a, coefficient b and discriminant, plus float
upper bound. It preserves extended sqrt/reciprocal/root arithmetic and the
original double root stores, returns the selected double on hit, and leaves
output unchanged on miss/error. It requires positive finite a; discriminant
<=0 rejects. The caller must still supply original coefficient generation and
broad phase, then apply vertex-specific normal/contact writes.

The first positivity comparison uses the extended plus root before the double
store; subsequent comparisons use stored doubles. This matters even for the
original's pathological inputs: a=1e308,b=0,discriminant=smallest positive double
rounds both double roots to zero, but the extended plus root remains positive.
The original then retains its default selected value 1 and accepts it when
upper>1. Native code preserves this behavior rather than replacing the block
with a generic minimum-positive-root function. For ordinary inputs, it selects
the smaller root strictly between 0 and 1 and strictly below upper. No query
lower bound is applied.

`tools/check_collision_vertex_time.py` executes the original block with
synthetic stored coefficients, stopping at the acceptance/rejection boundaries;
no arithmetic is replaced. All 10,009 cases match, including 1,102 hits with
byte-identical selected doubles and the underflow sentinel case. Evidence:
`artifacts/collision-vertex-time-oracle.json`. Six sanitizer tests and PS4 static
archive build pass. This does not yet implement a complete vertex contact;
coefficient generation, broad phase, normal updates and the separate edge
projection/roots remain next.

### Native complete single-vertex contact

`messiah_collision_vertex` implements the first-vertex branch of 0x428260:
strict world-sphere broad phase, quadratic coefficient construction, root
selection, normal reconstruction and conditional special-object update. It
requires positive body radius, explicit world broad-phase sphere and explicit
response-loop scale. It returns 1/0/-1 and preserves both states on miss/error.
It updates only sweep upper/marker/normal and, when special state is present,
face.special_object. Face object/metadata/edge values remain untouched.

Coefficient arithmetic preserves the original mixed storage: start-minus-end
x/y deltas are stored/reloaded as float, while z remains extended. Let these
be dx,dy,dz and o=start-vertex. Extended intermediates are:

- a=(dz*dz+dy*dy)+dx*dx;
- b=((2*dz)*(-oz)+(2*dy)*(-oy))+(dx*2)*(-ox);
- c=((oy*oy+oz*oz)+ox*ox)-radius*radius;
- discriminant=b*b-(c*4)*a.

The original stores a and b as double but retains their extended versions for
discriminant computation, then stores discriminant double for root selection.
Normal construction uses the selected double fraction times explicit response
scale, computes/stores each contact-center component float, and subtracts the
vertex before multiplying by extended reciprocal body radius. It does not
normalize away the original global/query scale mismatch.

`tools/check_collision_vertex.py` executes original 0x428260 up to the first
edge-entry instruction 0x4286c3, including all real vertex instructions. It
compares status, fraction, marker, normal and special-object bytes, and checks
preservation of other native contact fields. All 6,000 cases pass, with 1,953
hits, randomized endpoint offsets/radii/upper bounds, lower-bound variations,
world positions up to 10,000, special-state presence and differing global
scale. Evidence: `artifacts/collision-vertex-oracle.json`. The eleven full
original edge/vertex probe fixtures still pass after the probe extension.
Six sanitizer tests and the PS4 static archive build pass.

This function handles one vertex, not the following edge or polygon iteration.
Next translate edge projection/roots at 0x4286c3 and interleave vertex/edge tests
in original order before connecting to scene queries. Existing scene API is
still face-only; this milestone is not playable actor movement.

### Native edge coordinate preparation

`messiah_collision_edge_project` now implements 0x4286c3..0x428817 preparation
with explicit endpoints, supplied polygon normal and sweep endpoints. It stores
b-a, start-a and end-a as floats; normalizes the edge with original 0x420040
arithmetic; retains the double length; computes edge cross normal with original
float stores; and builds matrix rows `[cross[i],normal[i],edge[i]]`. Cross and
supplied normal are not normalized. Both relative endpoints are transformed
with the previously verified 0x467020 arithmetic. A zero edge remains zero,
matching the original helper, rather than inventing a replacement axis.

`MessiahCollisionEdgeProjection` exposes length, matrix and projected start/end
for the subsequent root/contact stage. Invalid/nonrepresentable inputs return
-1 without modifying output. This preparation alone does not report a hit.

`tools/check_collision_edge_projection.py` executes original 0x428260 until
0x428817 with vertex broad phase deliberately rejecting, and calls all original
normalization/cross/transform helpers unchanged. It compares double length and
all float matrix/endpoint bytes. All 6,000 cases pass, including 300 zero-length
edges and arbitrary supplied normals/world positions. Evidence:
`artifacts/collision-edge-projection-oracle.json`. Six sanitizer tests and PS4
static library build pass.

Next block 0x428817 computes perpendicular x/y motion and normalizes it;
0x428898 onwards constructs roots using the perpendicular direction and query
scale. Acceptance then checks interpolated along-edge coordinate against zero
and saved double edge length (0x428a2a..0x428a77). Thus the contact cannot be
replaced with a point root followed by a clamped edge coordinate. Preserve
original projection, root choices and segment bounds before writing normal.

### Native complete single-edge contact

`messiah_collision_edge` composes edge projection with original perpendicular
motion normalization, quadratic roots, along-edge bounds and normal writes.
It requires positive query scale/body radius and finite upper bound; returns
1 hit, 0 miss, -1 invalid, preserving sweep on miss/error. On hit it changes
only upper fraction, response marker (1), and normal. There is no contact/face
argument because this branch does not write special-object or polygon state.

Important preserved details from 0x428817..0x428b9a:

- x projected delta is stored float before squared length; y remains extended
  for that sum, then is reloaded float for normalization. Squared length is
  stored double before reciprocal square root.
- Normalized x is stored/reloaded float in the coefficient calculation; y is
  retained extended there. Both normalized components are stored floats for
  the contact-position calculation. Coefficient/discriminant stores are double.
- Roots are scaled by reciprocal query scale, not by recalculated projected
  displacement length. Root-order comparisons preserve the original strict
  entry-root behavior; equal roots (tangency) reject, as does entry<=0.
- Along-edge position uses (1-t)*projected_start_z+t*projected_end_z and must
  lie between zero and the saved double edge length. No clamping occurs.
- Local perpendicular contact position is transformed by the transpose basis,
  stored float, and normalized using original three-dimensional arithmetic.
  This path uses query scale, unlike vertex normal's response-loop global scale.

`tools/check_collision_edge.py` executes full original 0x428260 until the first
edge finishes at 0x428b9a, with only vertex broad phase deliberately rejecting.
All original vector helpers and edge instructions run unchanged. It compares
all 256 query bytes after mapping native outputs. All 6,000 cases pass,
including 560 hits, arbitrary supplied normals, translated endpoints and
zero-length edges. Evidence: `artifacts/collision-edge-oracle.json`. Six native
sanitizer tests, including ordinary hit/lower-bound behavior, upper rejection,
tangency and invalid scale, pass; PS4 static archive builds.

Next interleave complete vertex and edge calls in the original polygon order,
verify against full 0x428260, and then integrate the caller's face/boundary
selection into scene queries. Complete movement response remains outstanding.

### Complete polygon boundary composition

`messiah_collision_boundary` interleaves vertex i and edge i->next, wraps the
last edge, and supports three/four corners. It shares tentative sweep/contact
state across all tests so each hit tightens the next test's upper bound. It
commits only on a successful query with a hit; any later invalid input discards
earlier tentative updates. This is the complete 0x428260 boundary routine for
positive body radius/query scale, not a face-interior test.

`tools/check_collision_boundary.py` compares the full original routine (no
arithmetic replacement or early stop) with native composition. All 4,000
synthetic polygon cases pass, including 1,186 hits (514 triangles, 672 quads),
241 queries with multiple state updates, 187 vertex updates and 1,261 edge
updates. Query fraction/marker/normal and all mapped contact bytes match,
including special-object preservation across later edge hits. Cases vary plane
orientation, sweep direction, radius, upper/lower bounds, special-state presence
and response-loop scale. Evidence: `artifacts/collision-boundary-oracle.json`.
The original eleven-fixture probe remains passing. Six sanitizer tests and PS4
archive pass, including failure after a tentative vertex hit.

### Caller integration evidence

Static inspection of 0x42965b..0x429755 supplies the next required integration:
first call face routine 0x428140, then, if mode byte at frame+0x10c is nonzero,
call boundary 0x428260 **even when the face hit**. OR the two results. If either
hit, resolve material again and write query+0x5c material pointer, +0x94 object
pointer, and +0x98 caller owner/context pointer. These query associations are
separate from the face-global object/metadata (which boundary preserves).
Native runtime integration needs explicit tokens/IDs for all three, not host
copies of original pointers. The mode byte also participates in the previously
verified material predicate. Another flag (BH at 0x429560) instead selects
0x4279f0; that alternate path is not covered by the moving-sphere APIs.

Next add an explicit combined contact record and verify the original caller
face/boundary gating and association updates, then connect initial scene queries
and implement actual response/actor movement. Current scene API remains
face-only despite the standalone complete boundary routine.

### Verified moving-sphere polygon caller

`MessiahCollisionAssociation` records material, object and owner/context tokens
separately from `MessiahCollisionFace`. `messiah_collision_polygon_contact`
implements the moving-sphere caller after material filtering: face first,
boundary if mode!=0, OR hit status, update association when either hits. It
copies all states before testing and commits only on successful hit. Mode0
ignores sphere/response-scale arguments; mode!=0 uses the positive-radius/scale
boundary contract. The alternate ray/line routine remains outside this API.

`tools/check_collision_polygon_contact.py` executes the actual original caller
0x42965b through 0x429755, including full face/boundary routines and original
0x4895d0 lookup into a synthetic material table. It compares all 256 query bytes
(including material/object/owner at +0x5c/+0x94/+0x98) and 96 contact-global bytes
against native state mapped with equivalent tokens. All 4,000 cases pass:
1,217 hits, 656 final face contacts, 561 final boundary contacts, 1,334 mode0
queries. Evidence: `artifacts/collision-polygon-contact-oracle.json`.

The original fixture requires object+0xdc to reference a valid geometry
descriptor even though prepared vertices are supplied. The first fixture run
caught this missing setup as an unmapped read; the fixture now supplies a
zeroed mapped descriptor as in the earlier face oracle. No original math or
material lookup calls are stubbed.

Six sanitizer tests and PS4 archive pass. New unit coverage distinguishes a
boundary association from unchanged face-object state, checks rollback after a
face hit followed by invalid boundary input, and confirms mode0 ignores unused
sphere inputs. These results verify the polygon caller, not scene integration
or actor movement. Next add initial-scene association/material wiring and run
combined contacts through the existing bounded object/scene candidate paths.

### Initial-scene combined contacts

`MessiahSceneContactQuery` carries the explicit world broad-phase sphere,
response-loop scale, owner token, query kind and mode. New APIs
`messiah_scene_polygon_contact` and `messiah_scene_contacts` connect original
initial-pose geometry/material data to the verified combined polygon caller.
The latter uses the existing bounded scene/object traversal, reverse scene
candidate order, object flag exclusion and original local-sphere conversion.
The old face-only APIs remain available and share traversal internals.

Associations use local texture index+1 as material token, mesh index+1 as object
token, and the caller query.owner. These are scoped to this view; they are not
runtime-global material IDs. Runtime remapping/material changes and moving
poses remain unimplemented. Contact, face and association states commit
atomically on successful hit and survive errors unchanged. Two disjoint
workspaces and existing per-traversal/per-object budgets are required.

`tools/check_scene_contacts.py` independently traverses serialized scene and
object trees, filters flags/materials, and assembles triangle/quad metadata.
It then calls the verified generic polygon caller as the narrow-phase reference
and compares all three states to the composed scene API. It does not execute
the original full scene/response code. `--interiors` aims near face centroids;
the default aims just off the first polygon edge to exercise boundaries.

The centroid run passes all 319 files / 2,508 queries / 840,205 polygon tests,
with 2,372 hits and two final boundary contacts. Evidence:
`artifacts/scene-contacts-integration.json`. Degenerate zero-normal sample
sweeps are skipped because they have zero query scale. Original face-only
regression still passes 1,270 queries across all 319 files after traversal
refactoring. Six sanitizer tests and PS4 static archive pass, including a
boundary-only scene hit with correct association and unchanged face-object,
and unchanged output on object budget exhaustion.

The edge-targeted run also passes all 319 files / 2,508 queries / 839,694 polygon
tests, with 2,374 hits and 26 final boundary contacts. Evidence:
`artifacts/scene-contacts-edges-integration.json`. The majority remain face
contacts because entire scenes contain adjacent/overlapping faces; isolated
original boundary comparisons remain the stronger arithmetic coverage.

Next consume these contacts in the original response loop and represent its
runtime material/object associations. The combined query finds contacts only;
it does not yet implement sliding, movement correction or dynamic actor state.

### Native single response iteration (no auxiliary record)

`messiah_collision_response_step` translates 0x42a73a..0x42a948 with the
optional motion-record pointer EBP absent. This is a verified branch of the
real response loop, not yet the entire actor movement routine. It requires
positive scale, positive remaining-iteration count and upper fraction in [0,1].
It preserves the sweep/flags on error; fraction1 returns0 unchanged; a response
returns1 and commits updated movement plus ORed contact flags.

The original first sets 0x80000 when abs(normal.y)>double0.7, otherwise
0x100000. It computes traveled=scale*fraction in extended precision. If
traveled>1, it subtracts1 and advances start by direction*traveled, storing
floats. When traveled<=1, start is unchanged but traveled still contributes to
the remaining-distance subtraction. On the last iteration, end becomes this
adjusted start; original direction/scale remain unchanged.

Otherwise it forms the negative normal-direction dot (y+z then x) and stores
it double; projects the direction with that stored double and stores each
projected component double. End is float(projected*(scale-traveled)+start),
then separately float(end+normal*float1.01). It then executes original
end-minus-start float stores and 3D normalization to update direction and
scale. These are world units; the one-unit margin and 1.01 offset must not be
silently replaced by an arbitrary modern epsilon.

`tools/check_collision_response.py` runs the real response block and original
0x4200d0 direction helper without instruction replacement, with EBP=0. All
6,000 cases pass with exact start/end/direction/scale/flag bytes: 5,142 responses,
including 1,285 last-iteration responses. Evidence:
`artifacts/collision-response-oracle.json`. Six sanitizer tests and PS4 static
archive build pass. Queries include no hit, zero hit fraction, short/long travel,
varied normals and iteration counts. The optional auxiliary motion-record
branches, material accumulation, repeated queries and moving actors are not
covered by this API.

Next connect repeated scene queries with original iteration termination,
initial direction setup, contact/material accumulation and zero-length handling.
Verify that loop before treating it as actual movement; the single response
step alone is not a playable actor controller.

### Bounded movement loop and initial-scene adapter

`messiah_collision_move` now implements initial direction/length construction,
zero-motion exit, repeated world-sphere/query/response steps, material-bit
accumulation and iteration termination. It accepts a bounded query callback and
commits an entire `MessiahCollisionMove` only on success. Errors, including a
callback failure after an earlier response, preserve the input state. Callback
context side effects remain caller-managed. This covers the static-world,
no-cache/no-auxiliary-record branch; dynamic preprocessing is not implemented.

The original exhaustion behavior is deliberately preserved: if the final
iteration is consumed and the original limit was greater than one, output is
the last adjusted start, even if that final query missed. An earlier miss
returns the current target. With limit1, a miss returns the target, while a hit
uses the response step's stop at adjusted start. Every query resets upper to1
and clears only the material association; object/owner associations persist
until replaced. The call resets accumulated material bits, counts, special
object and query object/owner associations, matching the inspected branch.

`tools/check_collision_move.py` executes the complete original 0x42a270 with
only scene-query calls replaced by scripted contact outcomes supplied identically
to the native callback. Original direction setup, response, counters, material
accumulation and control flow execute unmodified. All 1,000 cases pass: 1,950
queries and 50 zero-motion cases. It compares query sequences and all sphere/
movement bytes presented to each query, final position, flags, material bits
and counters. Evidence: `artifacts/collision-move-oracle.json`. This is not an
end-to-end original scene-query comparison; the substituted query is explicit.

`messiah_scene_move` connects this loop to real initial-scene combined contacts.
`MessiahSceneMoveConfig` supplies owner token/owner flags, kind/mode, iteration
limit and existing traversal budgets. Material bits OR local texture properties,
owner_flags<<16 and 0x400 for object special-state presence. The adapter uses
current sweep scale as response scale, as the original loop does.

`tools/check_scene_movement.py` independently wires the generic loop's callback
to scene contacts and material/owner-bit computation, comparing complete native
movement state with the scene adapter. Across all 319 files, 1,270 forward/
reverse movements pass: 1,890 queries, 636 contacts, 635 adjusted final positions.
Evidence: `artifacts/scene-movement-integration.json`. This checks integration
using the verified generic loop, not a second independent response algorithm.
Six sanitizer tests and PS4 static archive pass. Unit cases cover real synthetic
scene collision, final-miss exhaustion semantics, budget rollback, callback
failure after an earlier hit, and zero-motion no-query behavior.

Next connect observable movement in the host harness and inspect actor callers
for required auxiliary state, then actor initialization/queries/animation. This
is collision-constrained movement, not a complete player controller or gameplay.


### Actor auxiliary motion response

Actor calls at 461caa/46226d use wrapper 42b0d0 with radius zero and
boundary mode zero; direct calls at 46234d/4623e7/462478 instead pass the
actor's unsigned radius at +19c and boundary mode one. Both supply the
four-float auxiliary record at caller stack +94, two iterations, and actor
flags at +8. The resulting auxiliary vector/scale feeds actor +13c..+144;
collision material and object associations are consumed separately. These
call sites establish a required state branch, not a complete actor controller.

`messiah_collision_response_motion` implements original EBP-nonzero response.
`MessiahCollisionMotion` contains the four-float record and three doubles for
loop scratch. If auxiliary scale is positive, projection uses
`direction + normal * (auxiliary_scale * negative_dot)` with original store
precision. Otherwise it copies the input direction to the auxiliary record
and reuses the existing double scratch (initially zero). A nonfinal response
then records the current sweep scale. Last-iteration and miss paths preserve
the auxiliary record. `messiah_collision_move_motion` resets scratch once
per nonzero movement and preserves all outputs on error. Existing no-aux APIs
wrap these variants without changing their ABI or behavior.

Both oracle tools accept `--auxiliary`: 6,000 response cases (5,142 responses,
1,285 last-iteration) match exact movement, flags, auxiliary and scratch bytes;
1,000 whole movement calls (1,950 queries, 50 zero motions) match query sequence,
position, flags, counters and auxiliary record. The response oracle includes
nonzero preexisting scratch; the loop oracle tests its original initialization.
Evidence: `artifacts/collision-response-aux-oracle.json` and
`artifacts/collision-move-aux-oracle.json`. Original scene queries are replaced
by scripted contacts in the loop oracle. The six sanitizer tests, viewer build
and PS4 static archive pass; no-aux oracle regressions also pass.

Next: radius-zero actor query path, initial direction record, actor setup and
scene integration of auxiliary motion. Dynamic preprocessing/cache, full actor
execution, gameplay and physical PS4 validation remain unimplemented/unverified.


### Point motion and auxiliary scene integration

The generic movement loop now accepts radius zero. Original actor wrapper
42b0d0 uses radius/mode zero; this follows the existing 42965b face path with
no edge/vertex stage. The alternate line query at 429568 is controlled by a
separate caller flag, not simply by zero radius, and is still unsupported.

`messiah_scene_move_motion` connects auxiliary response state to initial-scene
contacts; the old scene API remains a wrapper. The scene adapter explicitly
rejects zero radius with nonzero boundary mode to avoid entering positive-radius
edge/vertex routines. All movement and auxiliary outputs remain atomic on error.

Evidence: 4,000 prepared point/polygon cases match original contact/association
bytes (577 hits), and 1,000 radius-zero auxiliary movement calls match original
control/response with scripted scene queries (1,950 queries/50 zero motions).
Artifacts: `collision-point-contact-oracle.json`,
`collision-move-point-aux-oracle.json`. These do not constitute end-to-end
original scene or actor execution.

All 319 files pass independently wired scene adapter checks: 1,270 point motions,
1,870 queries, 616 contacts, 615 adjusted positions; auxiliary sphere variant:
1,270 motions, 1,889 queries, 635 contacts/adjusted positions. Artifacts:
`scene-movement-point-aux-integration.json`, `scene-movement-aux-integration.json`.
Synthetic scene tests exercise a known point contact and auxiliary output,
invalid mode rejection and joint rollback on budget failure. Six sanitizer tests,
viewer build and PS4 static archive pass. No actor initialization, playable
executable/PKG or console test yet. Next optional initial direction/scale record
and actor initialization/runtime connection.


### Prepared direction input

Core42a270 argument6 optionally supplies four floats. Original42a413..42a42e
copies direction XYZ and scale directly; it does not normalize or reconcile
these with the endpoint. A zero scale returns the start even when end differs.
Native `MessiahCollisionDirection`, `messiah_collision_move_prepared` and
`messiah_scene_move_prepared` implement that input, retaining existing wrappers
for calls without it. Finite nonnegative scale and finite direction are required;
errors preserve all movement/auxiliary outputs. Initial record is read-only.

Two full-loop oracle runs each pass 1,000 cases/1,884 queries/59 zero-scale
returns: prepared sphere without auxiliary, prepared point with auxiliary.
Random directions/scales deliberately differ from endpoints. Original query
calls are still replaced with scripted contacts, so this validates control and
response rather than original scene traversal. Evidence:
`artifacts/collision-move-prepared-oracle.json` and
`artifacts/collision-move-prepared-point-oracle.json`. Existing automatic-direction
auxiliary loop regression passes. Unit tests check zero-scale skip, failure
rollback, negative-scale rejection and a real synthetic scene contact.
Six sanitizer tests, viewer build and PS4 static archive pass.

Next actor initialization: source root is app/char.spt (not inside
MessiahScripts), including CharMain.hxx. Bob1 is declared in bob5.hxx and refers
to bobHeader/BobIdle and BobGen.hxx. CMP actor28-byte descriptors and
header542-byte records need semantic decoding and runtime construction; source
names alone are not a verified mapping to compiled ordinals.

### Actor ground-check input (2026-11-09)

`messiah_collision_ground_sweep` prepares the geometry passed by the original
actor ground-check path to `42a270`. It uses the vector at actor+0x30 plus the
vector at actor+0x1ac, rounds the start to float, then sets end Y to start Y-20.
Radius is the unsigned word at actor+0x19e, multiplied by the original 1.0
constant. Do not substitute actor+0x18 for +0x30 after movement: they are equal
in the constructor but their subsequent lifecycle still needs integration.

`tools/check_ground_sweep.py` executes original `448a9f..448b18` and
`448b63..448bca` without hooks. All 4096 cases match the native geometry bit for
bit, including zero signs and float rounding boundaries. The oracle also checks
scene/start/end pointers, query kind zero, one iteration, mode byte one, and
optional state arguments. Local result: `artifacts/ground-sweep-oracle.json`.
Invalid/nonfinite inputs or overflowing sums fail without modifying output.

This is preparation only. The caller must reproduce the action flag 0x10 gate
at `448b47..448b63`, select actor's scene (+0x234), execute the solver, and apply
the actor update. Original `448bed..448bfc` copies solver material flags from
0x5b1990 to actor+0x1cc, which query 26 reads. Other movement paths also write
this field (`461dc3..461dc8`, `4628de..4628e3`); ground checks are not its only
producer. A constructor zero alone does not establish a valid collision snapshot
for an arbitrarily chosen later game-counter snapshot. No fabricated material
state was added to the script probe.

### Ground check to scene/material snapshot (2026-11-09)

`messiah_scene_ground_check` now composes the verified ground-sweep input with
static scene movement and the material assignment used by query 26. It requires
kind 0, mode 1, one iteration and a positive foot radius. The scene, actor base
and offset remain explicit inputs. On success it commits both the detailed move
result and material flags; a real miss produces valid zero material. On any
failure neither output changes. Existing angle fields/validity remain unchanged:
this function does not perform the separate angle calculation or move the actor.
Callers must apply the action flag gate before invoking the enabled check.

The ASan/UBSan scene fixture verifies floor contact, material bit 8192, owner
flags, query 26, a subsequent miss clearing the previous material, and atomic
failure on exhausted traversal budget or invalid configuration. All seven tests
pass, and the OpenOrbis static archive builds.

`tools/check_ground_scene.py` exercises 319 original scene files with diagnostic
coordinates at the header point and an upward-facing polygon when available.
630 checks yielded 308 contacts and 322 misses. Results match separately prepared
native scene movement, including query-26 material reads. This is integration
coverage over real data, not an independent original-engine oracle. Local report:
`artifacts/ground-scene-integration.json`.

The script probe deliberately still lacks an authenticated live collision state.
Actor+0x1ac is updated through transformed animation/pose vectors (for example
`44c2dc..44c350`), so substituting a zero offset at an arbitrary counter snapshot
would not establish correct gameplay. Next integrate those pose-derived inputs
and the remaining ground response, or reproduce a complete initial actor tick.

Correction to the preceding pose-dependency note: tracing initialization shows
`442a73..442a7f` writes signed header+38 to actor+0x1b0. The actor allocation was
zeroed at `4452c1..4452ca`, so a constructor-shape snapshot has foot offset
(0, header-derived feet_offset, 0). Existing native core decoding already covers
this. `44c2d0` accepts three scalar deltas from callers including `45d042`; its
transforms alone did not establish that animation decoding is a prerequisite.
Later offset changes and original tick ordering still need implementation, but
an explicitly labeled constructor ground diagnostic can now run without them.
