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
