# Script runtime investigation

The supplied compiled `Messiah.cmp` is now structurally readable to exact EOF.
This is a research parser, not a script interpreter. Structural command links
are reconstructed; argument relocation, command dispatch and game behavior
remain unimplemented.

## Reproduce locally

```sh
python3 tools/cmp.py media/extracted/app/Messiah.cmp > artifacts/cmp-layout.json
python3 tools/script_catalog.py media/extracted/app > artifacts/script-catalog.json
python3 -m unittest discover -s tests -v
```

Original data and generated reports stay ignored. Synthetic tests cover every
section, optional payloads, inactive programs, hostile counts, all bytewise
truncations of two composite fixtures, and trailing data rejection.

## Compiled layout

Evidence comes from static inspection of the supplied original executable,
SHA-256 `4e4c223cd685df2a39dbef1f5817a24ebcd2f7624f48c4c5796e53c51307e7b1`.
Addresses below are original virtual addresses, not portable runtime pointers.
Loader `0x4b2e70` and writer `0x4b3040` establish section order. The header is
eleven little-endian u32 values, followed by these serialized sections:

| Header index | Records / payload | Loader evidence |
| --- | --- | --- |
| 0 | count × 264 bytes | main loader |
| 1 | count × 516 bytes | main loader |
| 2 | count × 103 bytes | `0x4b32e0` |
| 3 | 542-byte record, then u32 at +0 bytes | `0x4b3380` |
| 4 | 52-byte record, optional 36 bytes, children and u16 array | `0x4b34c0` |
| 5 | 28-byte record, variables and command program | `0x4b37b0` |
| 6 | 28-byte record, optional command program | `0x4b4050` |
| — | One global 28-byte record, variables and program | `0x4b4140` |
| 7 | count × 256 bytes | `0x4b4320` |
| 8 | byte count | main loader |
| 9 | count of 8-byte headers followed by sized payloads | main loader |
| 10 | byte count | main loader |

Command loader `0x4b39c0` reads 32-byte command and argument records with
flag/type-dependent extra payloads. `tools/cmp.py` expresses the precise offsets
and bounds checks. Numeric histograms deliberately retain field-offset names:
their meanings have not yet been established as VM opcodes or engine APIs.

The local file is 6,572,584 bytes. Its header is
`1954, 90, 32, 165, 1165, 267, 374, 333, 11, 4, 12`.
Parsing consumes all bytes and finds 84,276 command records and 79,822 argument
records. Exact consumption validates this file's serialization structure; it
does not establish execution semantics or support for other editions.

## Source inventory

The lexical inventory finds 128 source files, with 107 potentially reachable
from `char.spt`; all quoted includes resolve and no call parentheses remain
unclosed. It counts 65,438 call-shaped expressions with 271 distinct names.
These include declarations and control constructs, not only engine calls.
Case is retained for symbols; Windows-style include paths resolve without case.

Block-head counts include 267 actor declarations across case spellings, 165
ActorHeader declarations, 32 Light declarations and 90 particle declarations.
These match several CMP header counts, but are correlations only. Action and
subroutine counts differ. The inventory does not expand macros or evaluate
conditional compilation, so it cannot yet prove compiled coverage.

## Next implementation gate

The loader's structural-link routine at `0x4b3b49..0x4b3c18` is now reproduced
in Python and C99 (`native/src/program.c`). It sets sequential +4 links and
derives +20/+24 links from signed byte +0, marker byte +3 and kind byte +1.
The native interface uses indices and `SIZE_MAX` for absent targets, avoiding
32-bit original pointer assumptions. Serialized +20/+24 are zero throughout
the corpus; unexpected nonzero values are rejected rather than reinterpreted.
This is not yet a semantic claim about conditions, loops or branch execution.

An optional Unicorn oracle runs only that original instruction range, with
mapped local data and bounded instruction/time limits. All 642 programs,
84,276 nodes and 252,828 links agree between original x86, Python and native C.
Evidence: local `artifacts/cmp-link-oracle.json`. No Windows APIs or game
application are launched by this check. It requires the verified executable
hash and keeps original code/data local.

```sh
python3 -m venv .tools/vm-oracle
.tools/vm-oracle/bin/pip install unicorn==2.1.4 pefile==2024.8.26
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/program.c -o build/native-host/libprogram-compare.so
.tools/vm-oracle/bin/python tools/check_cmp_links.py \
  media/extracted/app/MessiahD3D.exe media/extracted/app/Messiah.cmp \
  --native-library build/native-host/libprogram-compare.so
```

The C component passes ASan/UBSan tests and cross-compiles in the OpenOrbis
archive. It takes already separated 32-byte records; native CMP scanning and
program construction are now available below. Engine execution is pending.
The link scan follows original behavior and
can be quadratic in program length; apply input limits when integrating it.

### Scalar conditions and dispatch entry points

Native `messiah_scalar_condition` now implements original predicate codes 1–6
from routine `0x44d510`. It is called by the condition-chain evaluator at
`0x46161a`; the code is byte +2 of the command record. For ordered operands,
codes are respectively equal, unequal, less, less-or-equal, greater,
greater-or-equal. The original x87 status handling treats unordered comparisons
as true for codes 1, 3 and 4 and false for 2, 5 and 6. This behavior is preserved,
including signed zero, subnormals and infinities. Unsupported codes fail
explicitly; integer/bitwise and remaining operations are not implemented.
The native source rejects fast-math, which would invalidate NaN handling.

`tools/check_scalar_conditions.py` runs the original routine in isolated Unicorn
and compares native results for 1,225 operand pairs × six codes = 7,350 cases.
Inputs include quiet/signaling NaN encodings and 1,000 seeded random bit pairs.
All pass (`artifacts/scalar-condition-oracle.json`). This verifies boolean
results, not x87 exception flags, a complete VM, or PS4 execution.

```sh
.tools/vm-oracle/bin/python tools/check_scalar_conditions.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libprogram-compare.so
```

Further original-code evidence for the next step:

- Operation dispatcher `0x451270` reads signed byte +0 of an argument/operation
  record, checks 1–78, and branches through `0x80aedc + type*4` at `0x4512bb`.
- Type 4 enters `0x451620`, switches on u32 +4 through table `0x80aae0`, and
  accepts values 0–248. Do not confuse these fields with command word +8.
- Compiler branches associate INITACTOR with type 2 (`0x4a51f9`),
  SPAWNPARTICLE with 29 (`0x4a5bfb`) and CALLSUB with 32 (`0x4ae0d3`).
  Runtime destinations are respectively `0x451460`, `0x45b9b0`, `0x45bc30`.
  These services are identified, not implemented or dynamically validated.
- Scalar operand resolver `0x44d990` distinguishes immediate values from local
  and global variable references via flag masks; native equivalent is described
  below. Full CMP relocation and VM integration remain unimplemented.

### Scalar operand resolution

`messiah_scalar_resolve` reproduces the valid scalar paths in `0x44d990`:

- Selector 1, 2, 4 or 8 picks its low/high flag bits. Neither bit means an
  immediate float; the high bit takes precedence and selects global scope.
- Float-encoded indices truncate toward zero. Global variables use the table
  pointed to by original global `0x5d25c8`; locals use actor field +0x218.
- Optional call parameters (`0x5ce328`) redirect low-bit references through
  six-byte entries: u16 kind plus float. Kind zero is an immediate, otherwise
  bit 0x10 selects a global reference and its absence selects a local reference.
  The redirect is one level, not recursively reapplied.
- Eight-byte variable records have their type at +2 and value at +4. Types
  1/4 contain float32; 2/5 are nonscalar; remaining types use signed int32.

Native tables are caller-owned bounded byte views. Invalid indices, missing
tables, nonscalar types and unsupported selectors return an error without
changing output. The original does not bounds-check and logs/returns zero for
nonscalar types; native failures deliberately prevent that from being mistaken
for supported behavior. Output uses double to preserve every int32 value, as
the original x87 result does. Conversion to float belongs at the original
consumer's rounding point, not at variable lookup.

`tools/check_scalar_resolver.py` compares 16,384 native results with the actual
original routine in isolated Unicorn: all 256 flags, four selectors, eight
fractional indices, with and without parameter redirects. Float/int types,
int32 extrema, signed values, subnormals and values above float's exact integer
range are included. All pass (`artifacts/scalar-resolver-oracle.json`). Native
ASan/UBSan tests additionally check invalid references and error behavior.

```sh
.tools/vm-oracle/bin/python tools/check_scalar_resolver.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libprogram-compare.so
```

### Native command traversal

`messiah_program_run` reproduces the traversal at `0x461460`, using the verified
index links and caller-provided condition/action callbacks. It handles node
kinds 0, 1, 2, 3 and 6, nesting, marker 255 and short-circuit markers 35/36.
Other kinds/markers fail explicitly. Callback errors propagate; completed
actions are not rolled back. A shared step budget bounds recursion and chain
scans; nesting beyond signed-positive depth 127 is rejected.

The oracle `tools/check_program_flow.py` executes the actual original routine
on 150 deterministic synthetic programs (7,009 serialized nodes). It compares
1,591 visited condition/action events, final value and returned position with
the native traversal. All match (`artifacts/program-flow-oracle.json`). Original
scalar conditions and global lookup execute in Unicorn. Engine operations at
`0x451270` are intercepted as explicit trace stubs returning deterministic values;
native action callbacks implement the same stub contract. This is control-flow
verification, not real engine-service execution or a playable script runtime.

```sh
.tools/vm-oracle/bin/python tools/check_program_flow.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libprogram-compare.so
```

Sanitized native tests cover a true OR chain, failed conditions falling through
to a sibling block, skipped children, callback trace/result propagation, bad
links, unsupported kinds and exhausted budget. The component also cross-builds
in the OpenOrbis archive. A complete condition evaluator (including engine
queries in the no-variable-left path) and engine operation services remain
necessary to execute supplied game programs faithfully.

### Native CMP input

`native/src/cmp.c` now scans the entire original serialization without Python,
allocation or execution. `messiah_cmp_scan` validates all sections and exact EOF,
then reports counts and postorder events for operations, commands and programs.
Each event carries its file offset, complete serialized length and child count.
Callers can retain borrowed spans or construct their own runtime descriptors;
no serialized pointer becomes a host pointer. Variable-sized payloads remain
inside their containing event span. Events are provisional until scan success;
callers must discard collected state if a later section fails validation.

Native/Python comparison agrees for all 164,740 events in the 6,572,584-byte
local CMP: 642 programs, 84,276 commands, 79,822 operations. The full original
file also passes the native ASan/UBSan scanner. Synthetic native tests cover
every truncation of a command/operation fixture, trailing bytes, callback
failure and 1,088 single-bit mutations. Four native tests and 41 Python tests
pass; the scanner also builds in the OpenOrbis archive.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/cmp.c native/src/program.c -o build/native-host/libcmp-compare.so
python3 tools/check_native_cmp.py build/native-host/libcmp-compare.so \
  media/extracted/app/Messiah.cmp
build/native-host/test_native_cmp media/extracted/app/Messiah.cmp
```

Local evidence: `artifacts/native-cmp-comparison.json`. This proves structural
native input support, not argument relocation, actual operation services or
successful execution of supplied original programs.

### Native program construction

`messiah_cmp_load_program` selects a zero-based program ordinal and constructs
caller-owned command records, verified index links, command descriptors and
operation spans. A zero-initialized output queries required capacities; -2
means more storage is needed. Descriptors preserve source spans and each
command's exact range in its operation list. Payloads remain borrowed from
the immutable CMP; original pointers are never installed into host objects.
Failures require discarding provisional outputs. The complete file is checked
on every call, including capacity queries, so this first implementation favors
validation over load speed; cache/build all descriptors in a later integration
if profiling shows this is needed.

All 642 original programs load under ASan/UBSan. The expanded native/Python
check verifies every command byte, all operation associations, source spans
and reconstructed links. Four native tests pass, including loading a synthetic
CMP and running its command through `messiah_program_run` with a trace action.
Missing ordinals, truncated input and insufficient capacities fail as expected.
OpenOrbis archive compilation passes. The synthetic execution is an integration
test; no original gameplay operation is implemented by its trace callback.

Next implement operation services against these descriptors and resolve the
remaining command operands, starting with deterministic scalar operations.

### Scalar variable writes

`messiah_scalar_operation` implements operation type 17 with subcodes 8 (assign),
10 (add), 11 (subtract), 12 (multiply) and 13 (divide). Evidence is the original
dispatcher at `0x459580`, table `0x80a974 + subcode*4`, and handlers
`0x4595d0`, `0x4596e0`, `0x459720`, `0x459760`, `0x4597a0`. Destination index
is u16 +8; flags at +1 choose scope; the source is float +4 resolved with
selector 2. Float destinations (types 1/4) are supported. Other subcodes and
destination types fail explicitly without a write. Local/global reference
parameter destinations are bounded; immediate parameter destinations are still
unsupported. The original writes floats without checking destination type, so
the native check prevents unsupported representations from being corrupted.

Arithmetic retains extended precision until the original float32 store point.
All 10,320 original-handler/native comparisons pass for the five subcodes,
local/global destinations and immediate/local/global sources. The test compares
both entire variable tables, including untouched entries. Inputs include signed
zero, subnormals, extrema, infinities, NaNs and seeded random bit patterns.

There is one explicit oracle correction: Unicorn 2.1.4 preserved a signaling NaN
in six assignment cases. A physical x86-64 CPU `FLD`/`FSTP` check confirms the
original instruction sequence quiets it, matching native output. The oracle
normalizes only that quiet bit; a native test preserves the hardware evidence.
This is host CPU evidence, not physical PS4 testing. No exception-flag behavior
is claimed. Local report: `artifacts/scalar-operation-oracle.json`.

```sh
.tools/vm-oracle/bin/python tools/check_scalar_operations.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libprogram-compare.so
```

The supplied CMP contains 10,486 type-17 operation records using these five
subcodes. That is static occurrence coverage, not execution coverage: native
condition/service integration, scope construction and many other operations
remain necessary before original programs can run faithfully.

### Integrated scalar runtime

`native/src/runtime.c` connects loaded CMP programs to real scalar condition and
operation implementations. `messiah_run_scalar` takes explicit mutable scopes,
borrows the CMP payloads, and reports completed condition/operation counts,
returned position/value and a failing command/operation index. It consumes a
shared budget for traversal and operations. Unsupported engine queries,
operations or references stop execution; preceding writes remain visible.
Use copied scope tables for diagnostic runs. It does not silently skip services.

The current condition path supports variable-left scalar comparisons and
numeric/variable right operands. Unflagged left operands require engine queries
and are rejected. String resolution and nonscalar operands remain unsupported.
The action path iterates the command's real operation spans and returns the
original default scalar-chain result 1 (original `0x45128b`, `0x45ea6d`).

`tools/check_scalar_runtime.py` checks complete serialized test programs against
original `0x461460`, operand resolution and actual `0x451270` arithmetic handlers
without engine stubs. All 90 cases match both variable tables, return value and
returned position (`artifacts/scalar-runtime-oracle.json`). These cover six
predicates, three comparison inputs and five arithmetic subcodes. Native tests
also check partial-state/error reporting and budget exhaustion. Five sanitized
native tests and OpenOrbis archive compilation pass.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/program.c native/src/cmp.c native/src/runtime.c native/src/model.c native/src/collision.c \
  -o build/native-host/libruntime-compare.so
.tools/vm-oracle/bin/python tools/check_scalar_runtime.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libruntime-compare.so
```

Static inventory identifies program ordinal 266 (three commands, two operations)
as a candidate using only implemented operation/condition shapes. Its program
offset is 5,008,817; execution is now verified below. All other nonempty programs require more
operation or condition support under this conservative whole-program filter.

### First original program execution

`messiah_cmp_program_info` now provides the owning serialized record and its
variable descriptors after validating the full CMP. It distinguishes header-5
owned scopes, header-6 inherited scopes and the global record. Program 266 has
owner offset 5,008,781 and one eight-byte variable descriptor at 5,008,809.
Its local variable is type 4, initially zero. No source-level actor name is
asserted from those structural fields.

`tools/check_original_scalar_program.py` loads the original program and local
descriptor bytes, reconstructs pointers only inside isolated Unicorn, and runs
the native equivalent with copied scope data. All 100 successive invocations
match variable bytes and return state after each invocation: 110 operations
and 100 condition evaluations. There are no operation stubs. The initial and
final local-state hashes happen to match; intermediate states are compared too.
Evidence: `artifacts/original-scalar-program.json`. These invocations have no
frame scheduling and do not establish actor/gameplay behavior or PS4 execution.

```sh
.tools/vm-oracle/bin/python tools/check_original_scalar_program.py \
  media/extracted/app/MessiahD3D.exe media/extracted/app/Messiah.cmp \
  build/native-host/libruntime-compare.so
```

A standalone C host probe now provides the same scalar execution path without
Python, Unicorn or Wine. It reads the original CMP, copies owned/local and
global variable descriptors, and stops on unsupported services. Original files
are never written. Nonscalar variable payloads are not relocated; the scalar
runtime rejects unsupported accesses. Inherited/global program invocations
require their own context and are not accepted by this probe.

```sh
cmake -S . -B build/script-probe -DMESSIAH_BUILD_SCRIPT_PROBE=ON -DMESSIAH_BUILD_TESTS=OFF
cmake --build build/script-probe
build/script-probe/messiah_script_probe media/extracted/app/Messiah.cmp 266 100
```

The standalone run passes. Program 0 originally stopped at command 1, operation
0, serialized offset 841,208, operation type 4 and u32 +4 value 30. That service
is now implemented below, advancing the probe to its next unsupported operation.
Native metadata tests cover owned/inherited/global cases and missing programs;
all 642 programs pass metadata/load traversal under ASan/UBSan. PS4 archive
cross-compilation passes; the probe executable itself is host-only.

### ModelAmbient service

Local script `MessiahScripts/Defines.h:487` names engine call 30 `ModelAmbient`.
The source sequence in `Enemies/bird.hxx:81` matches program 0's first calls:
ModelAmbient followed by CallSub. Original table `0x80aae0 + 30*4` selects
`0x452a60`; it resolves signed-word operands at +8/+10/+2 with selectors 1/2/4,
truncates to int32, then calls `0x44e0e0`. That routine writes model RGB fields
at +0x8c/+0x90/+0x94 through the actor's model pointer at +0x10.

`messiah_model_ambient` implements both paths without clamping:

- First argument positive: each argument multiplied by float32 1/255.
- Otherwise: if any current RGB value is less than or equal to double 0.3,
  return unchanged. Otherwise (including unordered comparisons), each is multiplied by float32 0.001 and its
  corresponding argument plus 1000. The integer addition preserves 32-bit wrap.

`messiah_run_script` accepts explicit caller-owned `MessiahModelState` and
dispatches this service. `messiah_run_scalar` retains its previous scalar-only
contract. Nonfinite/out-of-range argument conversions fail rather than use an
unsafe integer cast. The host probe explicitly initializes diagnostic RGB to
1,1,1; this is not a claim about actual actor defaults. Model state is not yet
connected to a renderer or a fully constructed actor.

All 2,056 direct original/native ModelAmbient comparisons pass, including
threshold branches, negative inputs, extended range, overflow-wrap cases and
seeded random inputs. The comparison checks all 256 bytes around the original
model fields for unintended writes (`artifacts/model-ambient-oracle.json`).
Native integration tests exercise decoded call dispatch and scalar-only rejection.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/model.c -o build/native-host/libmodel-compare.so
.tools/vm-oracle/bin/python tools/check_model_ambient.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libmodel-compare.so
```

Program 0 now completes its first operation, setting diagnostic RGB to about
8.03137 per channel, then stops at command 2 / operation 1. The next operation
is type 32 (CallSub), u32 +4 = 2134, at file offset 841,272. The corresponding
source sequence suggests `BackGroundTriggerChecks`; confirm the numeric
subroutine lookup and caller/local parameter semantics before executing it.
Five sanitized tests, the original-program-266 regression and PS4 archive
cross-build pass. Neither model rendering nor console behavior has been tested.

### CallSub execution

Original type-32 handling at `0x45bc30` lazily resolves u16 ID +4 via `0x43ee40`
(`0x460820`), saves parameter context `0x5ce328`, replaces it with the operation's
six-byte parameter array, executes the subroutine with the same actor, and
restores the prior parameter context. The header-6 record's first u16 is the
lookup ID; original list traversal selects the first match.

`messiah_cmp_find_subroutine` implements bounded ID lookup. The new
`messiah_run_script_calls` takes an explicit program lookup service; the host
probe caches loaded callees. Execution shares locals/globals/model and the
instruction budget, replaces only a copied scope's parameter view, and limits
call depth to a configured maximum (hard ceiling 64). No-parameter calls clear
the inherited parameter view for the call. Failed callees stop their callers;
the optional fault callback reports the nested location while the top-level
report identifies the failing CallSub. Earlier writes are retained.

All 31 original/native cases pass for actual lazy ID lookup, real scalar callee
execution, local/global destination parameters, immediate/local/global source
parameters and no-parameter calls. Variable bytes, return state and restored
parameter contexts agree (`artifacts/callsub-oracle.json`). Native tests add
missing lookup, bounded recursion and preservation on failure. The reader's
ID lookup does not assume that IDs equal program ordinals.

```sh
.tools/vm-oracle/bin/python tools/check_callsub.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libruntime-compare.so
```

The original probe resolves ID 2134 to ordinal 637 and enters that program.
Its next unsupported instruction is command 1 / operation 0 at offset
6,451,890: scalar type 17, subcode 9 (`_seti`), querying numeric ID 18. The local
source `CharMain.hxx:1734` identifies this sequence as BackGroundTriggerChecks;
its first query is `VColAngle`. Implement original query dispatch `0x44e1f0`
and this scalar assignment path next, with actual actor/collision state rather
than invented constant query results. Program 266 still completes 100 calls.
Five sanitizer tests and the PS4 archive cross-build pass; gameplay remains
unverified and no physical console execution is claimed.

### Collision queries and engine-query assignment

Original query dispatcher `0x44e1f0` selects:

| Script ID | Source field | Original handler |
| --- | --- | --- |
| 18 VColAngle | signed i16 actor +0x1b8 | 0x44e3be |
| 44 VColAngleFace | signed i16 actor +0x1ba | 0x44e939 |
| 26 VColMaterialProperties | actor u32 +0x1cc AND caller mask | 0x44e51a |

`messiah_collision_query` reads explicit `MessiahCollisionState`, requiring a
validity bit for each field. It neither generates collision data nor substitutes
zero when data is absent. All 3,060 comparisons with original query execution
pass on synthetic actor snapshots, covering signed boundaries and random
material masks (`artifacts/collision-query-oracle.json`). Angle units and the
physical interpretation of every material bit are not yet verified.

`MessiahScriptCalls.query` provides integer engine queries to the runtime.
Type-17 subcode 9 (`_seti`) invokes the selected query and stores its result
through the verified scalar write path. Engine-query conditions resolve the
mask/right operand, query the left value and then re-read the right operand,
following original evaluation order. Float-payload queries using the reserved
100,000,000 return sentinel remain unsupported; they fail explicitly.
Native integration tests cover query assignment, conditional execution, material
masking and missing-state failure. The getter oracle verifies actual original
query handlers; full engine-query script coverage is not claimed.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision.c -o build/native-host/libcollision-compare.so
.tools/vm-oracle/bin/python tools/check_collision_queries.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-compare.so
```

Producer evidence: original collision processing stores face angle at
`0x461fcd` and motion/contact angle at `0x46206d`, after calling `0x44df80`
on two-component vectors. The latter uses the difference between actor fields
+0x1e8/+0x1f0 and +0x30/+0x38, normalized by `0x420090`. Material state is
written at `0x461dc8` and `0x4628e3`, among other paths. Trace the whole collision
input/update path before supplying these values to gameplay.

The standalone probe has no actor simulation and deliberately still stops on
query 18; its diagnostic now states this explicitly. A solved getter is not a
solved collision engine. Five sanitized tests, the CallSub oracle, original
program-266 regression and PS4 archive compilation pass.

Next integrate decoded operands and implement actual operation services;
map a small deterministic program to source and reproduce its behavior in a
bounded host interpreter before implementing gameplay engine services. Actor
deformation, collision, audio and possession remain separate runtime work.

Original-game reference testing has reached the main menu in isolated Wine,
but gameplay is unverified. Later automatic attempts encountered changing
startup dialogs and black frames; Wine logged EGL/DRI errors. A software-render
capture showed the resolution dialog. Future tests must inspect each dialog
before injecting input. These results do not establish a game-runtime crash.
Temporary Wine/Xvfb processes were stopped; no console test was attempted.

### Contact-angle math

The finite-input math in `collision_math.c` follows original normalization
`0x420090` and angle helper `0x44df80`. Normalization uses extended intermediates,
then stores two floats. Zero vectors retain their original signed zeros. The
angle clamps the dot product to [-1,1], computes `acos(-dot)`, negates it when
`cross(a,b)>0`, and applies the original double/float scale constants. This is
approximately 4096 units per turn, with a supplemental-angle convention:
parallel vectors give +2048, opposite vectors 0, and a positive quarter-turn
cross product gives -1024. Zero vectors give approximately +1024; the original
helper does not special-case them. Nonfinite input is explicitly rejected.

`messiah_collision_angles` accepts caller-supplied X/Z contact normal, facing
and displacement vectors, normalizes them and atomically updates the two angle
fields and their validity bits. Material state is preserved. In the original
producer, normal is global collision normal X/Z; facing is actor +0x80 and
negated +0x98; displacement is (+0x1e8 minus +0x30, +0x1f0 minus +0x38), rounded
to float before normalization. The original stores each computed angle as a
double before truncating to a signed integer. The new API implements the math
on these explicit inputs; it does not find contacts, build actor transforms,
or replace the surrounding collision-state lifecycle.

```sh
cc -std=c99 -Wall -Wextra -Werror -fPIC -shared -Inative/include \
  native/src/collision.c native/src/collision_math.c -lm \
  -o build/native-host/libcollision-math-compare.so
.tools/vm-oracle/bin/python tools/check_collision_math.py \
  media/extracted/app/MessiahD3D.exe build/native-host/libcollision-math-compare.so
```

The bounded x86 oracle passes 2,010 normalization, 4,120 angle and 2,010 composed
angle cases. Inputs include cardinal/zero/subnormal/large vectors and random
finite float bit patterns. Normalized float bytes and all truncated angle
integers match exactly; returned double lengths also match in this corpus.
Maximum pre-truncation angle difference is 4.55e-13 (libm versus x87 FPATAN),
so full floating-point bit equivalence is not claimed. The composed cases call
the original helpers; they do not execute the full original collision solver.
Six native ASan/UBSan tests and the PS4 static archive build pass. This adds a
libm link dependency; PS4 executable linkage and console execution remain
unverified. Next trace contact generation and material writes, then construct
real actor/world inputs before enabling queries in the host script probe.


## Actor descriptor selection

`messiah_cmp_find_actor` resolves a signed actor ID to the first matching CMP
section5 descriptor, its program ordinal, and the first matching unsigned
section3 header ID. It validates the whole file before publishing offsets.
The API returns header payload length and raw descriptor fields +8/+10;
no original pointers are exposed or dereferenced. Missing actor/header and
malformed input return -1 with the output preserved.

Original evidence: actor lookup440650 sign-extends descriptor+6 and follows
+18 links; header lookup440610 zero-extends header+4 and follows +21a links.
Constructor4450e0 calls the actor lookup and resolves descriptor+4 to the
header when its cached pointer is absent (445cba). It allocates/zeros a 0x274
runtime actor at4452aa and copies actor ID to +17e. Further construction,
model loading, initial state/action and variable instantiation remain pending.
The actor variable-copy loop begins445713 and writes runtime +218.

`tools/check_cmp_actors.py` reconstructs both lists from independently parsed
serialized records and runs the actual original lookup routines. 275 queries
(267 corpus actor IDs plus signed/out-of-range boundaries) pass; 138 resolve
both an actor and a header. Missing header matches are preserved as errors,
not silently replaced. Evidence `artifacts/cmp-actor-lookup-oracle.json`.
Bob1 ID1439 resolves program ordinal83/header157, raw fields +8=1/+10=534.
The supplied source definitions independently name BOBHEADER157 and BOBIDLE534,
and bob5.hxx declares Bob1 with that header and initial action. This establishes
selection, not a constructed or animated Bob instance.

Synthetic tests cover negative signed ID versus unsigned 65535, duplicate ID
first-match behavior, missing header, every bytewise truncation and atomic
output. Six sanitizer tests, host viewer and PS4 static archive build pass.
Next decode header fields consumed by actor initialization and connect actor
variables/script program/model resources; no gameplay or PS4 PKG yet.


## Header-derived actor core

`native/src/actor.c` / `messiah_actor.h` add explicit portable core state and
`messiah_actor_core_from_header` / `messiah_actor_core_from_cmp`. These reproduce
the header-copy prefix442a00..442af5, called as part of actor initialization.
The CMP entry resolves the real definition/header and commits both outputs only
on success. It does not allocate model/AI/animation/script variables or establish
position/world ownership; it is a constructor component, not a complete actor.

| Header offset | Runtime field / behavior |
| --- | --- |
| +6 u16 | +180 flags; masked0x70 -> +18c |
| +8 u8 | +18d type |
| +9 byte | +198 scale, type-dependent signedness/precision |
| +18 i16 | +1bc (meaning not yet established) |
| +1c i16 | +1dc/+1de health/current limit |
| +1e u8 | +213 (meaning not yet established) |
| +20 u16 / +24 u16 | +19c body radius / +19e feet radius; zero feet uses body |
| +22 i16 / +26 i16 | +1a4/+1b0 floating body/feet offsets |
| +28/+2c f32 | +148/+14c gravity/terminal velocity |

Actor flags+8 OR0x100; field+1c0 becomes255. For type0x20 scale uses unsigned
byte times binary64 0.01; all other types use signed byte times binary32 0.01
plus1, with one final float store. The separate original branch442d2f is covered.
Nonfinite gravity values/truncated headers are rejected atomically.

`tools/check_actor_core.py` executes the original prefix without hooks and
compares every exposed field byte. All165 actual headers plus2048 synthetic
cases pass, including every byte value under both scale branches and feet-radius
fallback. `artifacts/actor-core-oracle.json` records the result. Actual CMP Bob
lookup yields body40/feet30, body offset10/feet0, gravity-2/terminal-20,
health6000, scale1. Six sanitizer tests, host viewer build and PS4 static archive
pass; no physical PS4 execution or playable actor is established.

Next: connect descriptor initial state/program/rank and mutable variable
instances (original445713..445806), then model resources and full actor spawn.
The rest of442a00 includes optional AI allocations/services and is not implemented.


## Per-actor variable instances

`messiah_actor_variables_from_cmp` validates the whole CMP and selects an actor
program's variable table using its established program ordinal. Caller-owned
storage contains the count*8 descriptors followed by independent12-byte payloads
for type2/5 vectors. Their descriptor+4 fields become u32 offsets within that
storage. Other descriptor values/metadata are copied byte-for-byte. The scalar
interpreter already rejects vector entries, so the table can be passed directly
to `MessiahMutableScalarScope.locals`; vector services use the bounded mutable
`messiah_actor_variable_vector` accessor instead of dereferencing old pointers.

Capacity queries return -2 and required count/bytes without touching storage.
Invalid/truncated files, nonactor ordinals and source/output overlap fail with
no writes. Each call initializes a new independent instance; it is not a live
reset operation to invoke every frame. No host allocations or original pointer
values are required. Explicit script vector operations remain unimplemented.

`tools/check_actor_variables.py` executes original constructor445780..4457f8,
replacing only its12-byte allocation service with bounded oracle storage. Input
vectors are relocated into oracle memory; output pointers are normalized to
native offsets before comparison. All267 actor tables,2855 variables and171
vectors agree exactly. Evidence `artifacts/actor-variables-oracle.json`.
Synthetic tests verify two-instance vector/scalar independence, a scalar add
through the existing interpreter API, immutable CMP input, vector type/bounds,
capacity failure, every bytewise truncation and overlap rejection. All6 sanitizer
tests and viewer/PS4 static archive builds pass.

Next combine descriptor/core/variable/program state into an actor instance and
run Bob's actual program with explicit engine services. World/model/animation
attachment and full gameplay remain absent; these tests are host initialization,
not PS4 or original full-actor execution.


## Actor instance and Bob program bring-up

`MessiahActorInstance` and `messiah_actor_instance_init` combine resolved
actor/header definition, core fields, owned local variables, model ambient and
initial script state. Descriptor+8 becomes state (original442b37..442b42), +10
is retained as initial action ID, +12/+13 become rank/field18e (442b12..442b28).
Header flags OR4 follows442b25..442b3b. Ambient RGB1 follows the actual model
allocation's442588..44259e initialization. This does not attach a model, create
an animation/action-list object, initialize AI or place an actor in the world.
Capacity failure only reports local-storage requirements; malformed input
preserves the instance. Reinitializing explicitly resets its state/locals.

The host probe now accepts an actual signed actor ID:

```sh
cmake --build build/script-probe
build/script-probe/messiah_script_probe media/extracted/app/Messiah.cmp --actor 1439 1
```

Bob resolves program83/state1/action534/rank8,34 local variables, body radius40
and health6000. Its initialized locals/model enter the existing interpreter.
The first run intentionally fails at command1/operation0 before any completed
operation: type23, flags137, serialized offset4850199. Source BobGen.hxx begins
with a Print, but type23 semantics still require original-handler investigation;
no operation is skipped or assigned a guessed effect. Evidence:
`artifacts/bob-actor-probe.log` (expected exit1). No world/query simulation is
supplied yet. The old program266 probe still passes100 invocations/110 operations.
Six sanitizer tests, host viewer and PS4 static archive build pass. Next implement
this original instruction, then continue Bob execution into required services.


## Type23 Print and next Bob service

Dispatcher451270 maps type23 to45b4d0. After the debug actor filter,45fbb0
converts the signed integer at operation+4 to float and resolves selector1 via
44d990. It emits the text at relocated+12, then `%6.2f\n` for values other than
sentinel-1 or just newline for-1. Operand resolution precedes that sentinel test.
Native `messiah_script_print_decode` bounds-checks the inline string payload,
resolves the same operand and emits a structured text/value event. Host sink
writes text literally (never treating game text as a host format string).

`MessiahScriptCalls` now has an explicit print sink and `suppress_print` flag.
Suppression represents the host-evaluated original debug actor filter and runs
before operand resolution. Otherwise an absent/failing sink fails execution;
there is no implicit instruction skip. CallSub inherits these services. The
original debug-selection globals themselves are not yet wired to game input.

`tools/check_script_print.py` compares1,000 cases with actual45fbb0 and44d990,
replacing only logging output. Text, optional-value decision, exact double value
and original format selection agree for immediate/local/global inputs. Evidence
`artifacts/script-print-oracle.json`. The oracle does not compare the host text
formatter or debug filter. Unit tests cover literal-percent text, missing sink,
suppression-before-invalid-local, missing NUL and immutable error outputs.

Bob now prints HANGING:0.00, enters CallSub2822/program386, then stops at query4
mask256 in its first condition. Source BobGen calls Sub_SqueezeCheck immediately
after that print; declaration is Enemies/SharedPain.hxx:1315. Evidence
`artifacts/bob-after-print.log` (expected exit1), one completed operation.
Next establish query4's original actor field/mask semantics and connect it to
actual initialized actor state. Six sanitizer tests, scalar266 regression and
viewer/PS4 static archive builds pass. Full actor simulation/gameplay remains.


## Initialized actor query services

`messiah_actor_query` exposes only fields currently represented by the actor
instance. The host probe supplies its actual initialized instance to this
service; unknown/action/world queries remain failures. Actor flags+188 start
at0x02000000 as explicitly set at4452f0..44530a after constructor zeroing.
This is the implemented constructor prefix, not proof of all subsequent spawn
services or future physics changes. The fields remain mutable runtime state.

| IDs | Original field/operation |
| --- | --- |
| 1 / 2 | u16+180 AND8 / AND2, independent of supplied mask |
| 4 VTrigger | u32+8 AND mask |
| 7 | u32+194 state AND mask |
| 22 | u16+180 AND mask |
| 31 | u8+18d type |
| 45 VActor | signed i16+17e |
| 46 | u16+19e feet radius, or body+19c when zero |
| 50 VHealth | signed i16+1dc |
| 67 VActorFlag | u32+188 AND mask |

`tools/check_actor_queries.py` executes original44e1f0 against explicit snapshots;
10,240 comparisons across all10 queries pass, including signed boundaries,
high-bit masks, independent state/trigger/actor flags and radius fallback.
Evidence `artifacts/actor-query-oracle.json`. This checks reads, not complete
field production by an animated actor. Unsupported query59 preserves output.

Bob now completes Print and CallSub2822/Sub_SqueezeCheck, then stops on query59
VActionList with right operand1540 at command4. Evidence
`artifacts/bob-after-actor-queries.log`, expected exit1,2completed operations.
Query59 enters44eaa2, resolves the original command's right operand through
44d990 and looks up the action/list through440680; lists use record+2==255
and signed16 IDs at+28. Initial action534 alone is not a list-membership result.
Next decode the compiled action/list records and their relation to the current
actor action; do not fake query59 from a guessed comparison. Six sanitizer
tests, scalar266 regression, viewer and PS4 static archive builds pass.

### Action index and VActionList membership

`messiah_cmp_actions` loads a caller-owned section4 index after validating the
whole CMP. It preserves record/member offsets, count, ID, type and class mask;
child animation payloads remain borrowed and unexecuted. Capacity queries return
-2; malformed files leave the index/count unchanged. Arrays must be disjoint.

`messiah_cmp_action_match` implements original44eb29..44ec3a membership with an
explicit current action (actor+182) and AI class (actor+258 pointer, then+160).
A direct action scans signed16 members against the unsigned current action,
without filtering its class. Type255 outer lists look up referenced actions,
filter their nonzero class masks against the actor class, then scan their member
arrays. This expansion is one level, even if a referenced record has type255.
The first outer reference is signed16; subsequent references are unsigned16 in
the original loop. A match returns the queried ID, otherwise0. The terminator
isffff; bytes after it are ignored. Missing references, empty outer lists and
unterminated/bounds-invalid member spans fail without publishing a result.
This deliberately rejects malformed spans even when an early member matched.

`tools/check_action_lists.py` independently indexes the real CMP, relocates its
records/member arrays into Unicorn memory and executes the original membership
stage and440680 lookup without replacing those functions. All1165 index entries
match;29,103 valid membership comparisons match, including7,889 hits. Record762
is an empty outer list: original44eb38 dereferences its null member pointer in
this test snapshot; native rejects it. That case is reported separately, not
counted as a successful original membership comparison. Evidence stays local:
`artifacts/action-list-oracle.json`. This is not an operand-resolution, complete
constructor, animation playback or gameplay test.

Constructor follow-up:440a70 returns the looked-up action record after preparing
its animation resources;4456e1 reads its ID at+0 (not+6 or a child record), then
4456e4 writes actor+182. Initial ID534 therefore is the current ID at that point
for Bob. Query59 is not connected to the actor service yet: AI class initialization
and subsequent constructor effects still need checking. Bob's existing probe
continues to stop explicitly at query59 rather than assume an AI class.

### Actor action-query wiring

Actor instances now carry mutable `current_action`, `ai_class` and `has_ai`.
The AI allocation branch442b51 checks type&0x18;442be4..442bea copies the header's
u32+104 to AI+160. No AI class is inferred from header flag/class bits. The native
fields describe this constructor snapshot, not a fully allocated AI subsystem.
Initial current_action copies initial_action:440a70 returns the selected action
record and4456e1 copies its u16 ID. Animation resources/playback are still absent.
The host probe verifies that a nonzero initial action exists in the indexed CMP.

`messiah_actor_action_query` uses the actor's current action/class with the action
index, and is the probe's explicit query59 service. It rejects missing AI state,
negative/out-of-u16 query IDs and malformed/missing lists. Query0 returns0 without
AI access. Non-AI direct action queries are not supported by this service yet,
even though the lower-level membership API supports them. The mutable current
ID is independent of the original initial ID; no animation advancement is faked.

`tools/check_actor_action_state.py` executes442b51..442c5b, including4b82f0, with
only the allocator replaced. It compares class/presence on165 real headers plus
512 synthetic headers covering every type byte. All677 cases pass (469 with AI).
It also checks4456d8..4456eb's isolated ID copy, including high/signed boundaries.
This does not emulate440a70's resource loading or the complete actor constructor.
Evidence: `artifacts/actor-action-state-oracle.json`. The prior10,240 integer
query comparisons still pass after the instance ABI extension.

Bob1439 initializes current534, AI present, class0x00102010 and now passes the
VActionList conditions. The probe stops at command13/operation15, type50flags0,
serialized offset4851123, with2 operations completed. Evidence:
`artifacts/bob-after-action-list.log` (exit1 expected). This type is ActorFlag:
dispatch45cbc0 resolves signedint+4 through scalar resolver44d990, then switches
on u16+2; this operation uses38/_clr and mask0x08000000. No actor mutation is
implemented by this step. Next implement the exact mutation/operand semantics
and connect it as an explicit service. Six sanitizer tests, program266 over100
invocations, viewer build and PS4 static archive build pass. No PS4 executable,
package or physical gameplay verification yet.

### ActorFlag mutation (type50)

`messiah_script_actor_flag_decode` resolves signedint32+4 converted to float
through the existing scalar resolver (selector1), then reproduces the original
45cbf0..45cc42 double-bit conversion. It uses unsigned bit operations and the
x86 masked shift count, avoiding undefined C floating-to-integer overflow.
This matters for masks such as0x80000000, rounding at24-bit precision, and values
outside the usual signed integer range. Truncated/unsupported payloads and
invalid scalar references fail without publishing outputs.

`messiah_actor_flag` applies mode8 or36 as OR to actor_flags (+188), mode38 as
AND with complemented mask. Mode8 is not replacement. Other modes are original
no-ops after operand evaluation. The runtime dispatches type50 through an
explicit actor_flag callback in `MessiahScriptCalls`; no callback means failure.
The host probe mutates the actual instance, so later VActorFlag queries observe
these changes. The callback struct ABI and the CallSub oracle were updated.

`tools/check_actor_flag.py` executes original45cbc0 through45ea56, including
44d990 operand resolution and460c80/460ca0 mutation, without hooks. All5,000
comparisons pass: immediate/local/global operands, scalar integer/float types,
high-bit/large/nonfinite values, modes8/36/38 and no-op modes0/65535. Evidence:
`artifacts/actor-flag-oracle.json`. Runtime tests check mutation visibility,
set-as-OR behavior, missing callbacks, malformed spans and failed resolution.
The31 original CallSub cases and scalar program266100-invocation regression pass.

Bob now completes4 operations and stops at command28/operation32, type9flags0,
serialized4852195 (`artifacts/bob-after-actor-flag.log`, expectedexit1). Type9
is Direction: handler459080 uses the same operand conversion, then mode8/36
branches45f800,38->45f7f0,42->45f7d0,43->45f7b0,44->45f790. Current operation is
mode38 with mask0x8000. Its state mutation remains unsupported pending exact
field/side-effect checks. Six sanitizer tests, viewer and PS4 static archive
builds pass; still no executable/PKG or physical-PS4 gameplay verification.

### Direction mutation (type9)

`messiah_script_direction_decode` shares the verified integer operand conversion
with ActorFlag while retaining type-specific validation. Direction executes via
an explicit `MessiahScriptCalls.direction` callback. `messiah_actor_direction`
mutates the actor's core.flags (+8) for modes8/36 (OR) and38 (AND~mask). Modes42
and43 OR/clear a separate linked flags field, corresponding to actor+268's target
at+8. Mode44 ORs that linked field into core.flags, ignoring the resolved mask.
Unknown modes are original no-ops after operand resolution. The caller must
provide the linked field for42..44; a missing target fails without changing
state. The host probe has no linked input object yet and passesNULL explicitly.

`tools/check_actor_flag.py --direction` executes original459080 and its mutation
branches45f790..45f800 with no hooks. All5,000 cases pass for modes8/36/38/42/43/44
and no-op modes0/65535; both own and linked fields are compared. It also covers
immediate/local/global operands and signed/high-bit/large/nonfinite values.
Evidence: `artifacts/direction-oracle.json`. Runtime tests verify query4 observes
Direction changes while actor_flags remains separate; missing callback/linked
object and invalid operands fail atomically. The5,000 ActorFlag cases,31 CallSub
cases, scalar266100-invocation regression and six sanitizer tests also pass.

Bob now completes5 operations, then stops on query16 VActiveTime at command29
(`artifacts/bob-after-direction.log`, expectedexit1). Original44e387 simply reads
actor+190. Its producer needs investigation before wiring a lifecycle: stores
at441d2e,44af77,44b0ae and4b8e18 are useful starting points. No counter is faked
or automatically advanced by repeated probe invocations. Viewer and PS4 static
archive builds pass; no executable/PKG/physical-console result yet.

### Active-time and short counter state

`MessiahActorInstance` now holds u32 active_time (original+190) and u16 field214.
New actors start with both zero:4452bf..4452ca clears the new0x274-byte allocation.
Query16 reads active_time as an integer bit pattern; query52 zero-extends field214.
`messiah_actor_advance_counters` reproduces the bounded counter stage with32/16-bit
wraparound. It is not a scheduler and is not automatically called by the script
probe. A caller must reach the corresponding completed actor update first.

The paths44af11/44b048 execute461460 before motion/service calls447db0/447870/
4492d0 and the counter increments44af55/44b08c. A further path increments both
at462f70 after its actor services. Skipped actors and failures are not equivalent
to completing these stages. Restore code441d2b reads active_time from a saved
record+1c; it is not a reset. Some other raw+190 references belong to different
object layouts (e.g. coordinates), so they must not be treated as actor clocks.

`tools/check_actor_counters.py` verifies original new-allocation zeroing and all
three isolated increment blocks.6,144 comparisons pass, including wraparound;
unrelated native fields remain unchanged. It does not execute the surrounding
scheduler or services. `check_actor_queries.py` now covers12 queries/12,288 exact
comparisons; the677 action-state constructor cases also pass with the extended
instance ABI. Evidence: actor-counter-oracle.json and actor-query-oracle.json.

Bob now reads VActiveTime0 and enters CallSub2585/program489,
Sub_ChangeStateToNormal. It stops on that routine's first operation:type8flags0,
mode38,mask0x200000,serialized6371950 (caller command29/op33,5completedops).
The probe now reports nested operation type/offset rather than only its CallSub
site. Evidence: `artifacts/bob-after-active-time.log`, expectedexit1. Next is
State/type8 handler458f00, which clears field214 before operand resolution.
No full actor frame is simulated yet. Six sanitizer tests, scalar266 regression,
viewer and PS4 static archive builds pass; no PS4 executable/PKG/hardware proof.

### State mutation (type8)

`messiah_script_state_decode` resolves the signedint+4 operand through the shared
original integer conversion. Mode39 additionally resolves signedint+12 using
selector4, so its replacement can independently use local/global scalar scope.
Other modes do not evaluate the second operand. `MessiahScriptCalls.state` is an
explicit service; missing callbacks fail. `messiah_actor_state` resets field214
on each valid invocation and applies modes8=replacement,36=OR,38=clear,
39=clear-then-OR-replacement,44=OR-linked-state. Unknown modes still reset field214
without changing state. Unlike ActorFlag/Direction, State mode8 replaces bits.
Active_time is unchanged. Mode44 requires the linked actor's state explicitly;
the host probe does not yet have that object and fails if it is requested.

Original458f0e resets field214 before operand evaluation, and mode39 clears the
first mask before evaluating the second operand. Native validates the operands
and required target before any mutation: for valid scalar operands (which do not
read actor state) the final result is identical. Invalid references/payloads and
missing linked targets fail atomically rather than reproducing a crash or partial
mutation. This deliberate failure behavior is covered by runtime tests.

`tools/check_state.py` executes original458f00 through45ea56 with no hooks.
6,300 comparisons pass across all supported and no-op modes, independently
scoped operands, integer/float descriptors, high-bit/large/nonfinite values,
linked state and counter reset. Evidence: `artifacts/state-oracle.json`.
Shared conversion regressions pass for5,000 ActorFlag and5,000 Direction cases;
CallSub31 cases, scalar266100-invocation regression, six sanitizer tests, viewer
and PS4 static archive builds also pass.

Bob now executes12 operations and reaches CallSub2546/program503,
Sub_SetCameraNormal, from Sub_ChangeStateToNormal. Its first operation is
CameraGroundClearance/type38flags0, signedint value100, serialized6382886.
Original45c0e0 resolves signedint+4->float->scalar selector1, then stores float at
[global5ce300]+1c4. That global execution target must be identified and represented
before wiring the service; it must not silently be assumed to be the script
actor. Evidence: `artifacts/bob-after-state.log`, expectedexit1. No full frame,
PS4 executable/PKG or physical-console gameplay is verified.

### Shared camera ground clearance and header class

The camera property target is not the current script actor. The outer update
passes its shared context as462df0's second argument (4642b3/4642d3);462f16..462f1a
stores that argument in5ce300. Type38 writes float[5ce300]+1c4 after resolving
signedint+4 converted to float with scalar selector1. This target remains shared
across actor script calls. The fallback464491 also installs the update context.

`MessiahCameraState` now holds ground_clearance and explicit validity. It is a
separate caller-owned object; zero initialization means the property is unknown,
not that the original clearance default was zero. The type38 callback writes
the resolved float and marks it valid. The host actor probe supplies this shared
object independently from the actor. No view transform, camera collision, or
renderer control is claimed by this property implementation.

`tools/check_camera_clearance.py` executes original45c0e0, including the scalar
resolver, with no hooks.3,000 comparisons pass across immediate/local/global
operands, integer/float descriptors and nonfinite/high-bit values. The test
alternates two shared targets, compares exact float bytes, and verifies that
actor memory, the other target and unrelated camera bytes remain unchanged.
Evidence: `artifacts/camera-clearance-oracle.json`. Invalid operands, missing
callbacks and target isolation are covered by native runtime tests.

The next condition exposed an important distinction: query66 VAIClass reads
header+104 through actor+14 (44ed52), not mutable AI+160. Instances now retain
header_class separately from ai_class and query66 applies the supplied mask.
All13 integer queries match across13,312 original comparisons, including
opposite header/AI classes. The677 constructor snapshots also check header_class
independently even when the type has no AI allocation.

Bob now writes clearance100 and passes VAIClass16, then stops on type15 Camera
in Sub_SetCameraNormal2546/program503 command1/op1, serialized6382950. Its raw
arguments are250 and70; handler459430 is next.13 operations completed before
this failure (`artifacts/bob-after-camera-clearance.log`, expectedexit1). The31
CallSub cases, scalar266100-invocation regression, six sanitizer tests, viewer
and PS4 static archive builds pass. No PS4 executable/PKG/physical gameplay yet.

### Camera and Target pairs (types15/16)

The shared camera state now distinguishes desired/current Camera and Target
pairs. Type15 resolves signedint32+4 with selector1 and signedint16+8 with
selector2, storing floats at context+1a8/+1b0. Type16 has the same operand rules
and writes+1b8/+1c0. These are native script units, not inferred radians or a
computed view transform. Invalid operands fail before publishing either value.
The original writes the first field before resolving the second; valid scalar
inputs agree, while invalid references intentionally fail atomically natively.

`MessiahCameraControls` explicitly carries original byte4f89d8 and global7fdd80/
float7fdb18. With interpolation disabled, desired values also copy into current
Camera+1a4/+1ac or Target+1b4/+1bc. With interpolation enabled those fields and
their validity remain untouched. Type15 updates an enabled override distance
only when its previous value is ordered and nonzero; zero (including negative
zero) and NaN follow the original no-update branch. Type16 leaves it unchanged.
The probe uses explicit controls{interpolate1,override0,distance0}; byte1 matches
the executable's static interpolation initializer, but this is not a full
post-startup/input-controller reconstruction. Actual interpolation and camera
collision/view generation remain unimplemented.

`tools/check_camera_pairs.py` executes original459430/4594f0 through45ea56 with
no hooks.3,600 cases compare both independently scoped operands, signed16 angles,
float/int descriptors, every camera property, interpolation policy and override
writes (zero/nonzero/NaN/infinity). Actor memory and unrelated context bytes stay
unchanged. Evidence: `artifacts/camera-pair-oracle.json`.3,000 clearance cases and
31 CallSub cases pass after their ctypes ABI updates; native tests check atomic
failures, selected-target state, missing controls/callbacks and validity.

Bob completes Sub_SetCameraNormal and Sub_ChangeStateToNormal, reaching19
completed operations. Desired Camera=(250,70), Target=(-120,20), clearance100.
Next is query28 VGameCounter, right operand2, command30 (original handler44e532).
Evidence: `artifacts/bob-after-camera-pairs.log`, expectedexit1. Investigate the
global counter's producer/update ordering before exposing a snapshot. Six
sanitizer tests, scalar266100-invocation regression, viewer and PS4 archive builds
pass; no rendered-camera/PS4 executable/PKG/physical-console proof yet.

### Shared game-counter snapshots

Query28 VGameCounter reads global715390 directly (44e532), ignoring its mask.
It is distinct from actor active_time. Reset blocks42e0ba/47239a set it to0;
444009 explicitly sets2 on the examined level-transition path.463724 increments
it modulo32 bits. The463240 stage runs the global program at46340a before this
increment; the inspected outer loop calls463240 at46425e and actor updates later
at4642ba/4642da. Therefore this counter must not be incremented once per actor or
once per nested script call. Complete startup/restore/scheduler behavior remains
outside the current probe.

`MessiahGameState` is a separate caller-owned shared snapshot with explicit
validity. `messiah_game_counter_set` publishes a known value; query28 and advance
fail while it is unknown. `messiah_game_counter_advance` is only the verified
counter stage, not a full tick. `tools/check_game_counter.py` compares4,096 reads
through original44e1f0 and4,096 original463724 increments plus the three reset
blocks. Signed/wraparound boundaries pass. Evidence: game-counter-oracle.json.
Native tests verify unknown-state failures, query integration and that script
execution does not implicitly advance this counter.

The actor probe accepts an optional final `game-counter-snapshot:u32` argument:
`messiah_script_probe Messiah.cmp --actor 1439 1 2`. This is an explicit snapshot,
not a claim that complete level initialization ran. Without it, query28 still
fails as unknown. Invalid/negative/out-of-u32 arguments fail before execution.
Counter2 and3 both execute19 operations, then diverge as expected:

- Counter2: command33 query26 mask8192 (collision material context missing), local evidence
`artifacts/bob-game-counter-2.log`.
- Counter3: command30/op35 type7 SpawnAction, ID586, serialized4852355, handler458d70;
`artifacts/bob-game-counter-3.log`.

Both stop with exit1; neither branch is bypassed. Next work must attach actual
actor/world collision state and implement action resource selection/playback.
In particular, updating only current_action without original spawn effects is
not a complete SpawnAction service. Six sanitizer tests, scalar266 regression,
viewer and PS4 static archive builds pass. No full frame or PS4 gameplay yet.

### Current and previous action reads

Actor query 3 (`VAction`) reads unsigned actor+0x182 at original 44e257,
ignoring the mask. It now returns `MessiahActorInstance.current_action`, which
is updated by the real native SpawnAction transition, rather than the initial
constructor action. Query 61 (`VOAction`) similarly reads unsigned actor+0x184
at 44ec74. The host probe exposes its existing previous-action cache only when
animation initialization has established ownership of that history. No ABI
field was added to the actor or script callback structures.

The dispatcher oracle passes 14336 comparisons across 14 native queries and
1024 independent original previous-action reads. The runtime test checks query
3 after a real SpawnAction callback with masks zero and 510. Seven sanitizer
tests and the PS4 archive build pass. Local report: action-queries-oracle.json.

The Bob constructor-ground probe now reaches command 45, operation 58, type 4,
call 208 (`AIupdateAIvars`, confirmed by original script Defines.h). It still
completes 23 operations; the progress is through additional conditions, not
extra executed actions. Log: artifacts/bob-action-history.log. AI updates remain
unsupported, and no whole-engine/PS4 execution is implied.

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
Attachment4479b0/list removal now has a native snapshot/world adapter; see the
2026-11-11 attachment checkpoint at the end of this document.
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

Empty initial actions: `messiah_world_actor_prepare_animation` now retains
an owned action record even when its animation list is empty. This follows
445708/44570d and 44091e/4409f9: selection returns NULL without advancing RNG
or writing the ordinal. The native selected index is SIZE_MAX; playback group
is NULL. Resource budget and actor/RNG failure atomicity are tested. This does
not relax `update_pose` or action transitions: rigid/zero-node actor updates
still need their original path, and HALO is not yet spawned by the script VM.

Null animation clock: full original447db0 returns at4487d1 when actor164 is
NULL, before changing phase or flags. The native clock helper now accepts
NULL group/action and clears only its output effect report. 1024 poisoned
actor snapshots verified unchanged against the full original function, plus
8192 prior nonempty clock cases. HALO's isolated script probe with action294,
explicit S1R4 start position, frozen counter0 and no linked actor passes two
invocations (8operations total). This is not a live type1 spawn or lifecycle
proof; world rigid actor/model update remains unimplemented.

Parented spawn preparation now has an owned world API. It initializes both
orientation matrices, pending rotation and the original268 animation-source
relationship using resolved constructor arguments. A type8 child inherits its
parent's source; ordinary children use the direct parent. The header104bit10 /
parent-source type20 special case resets both matrices to identity and removes
the source link while preserving pending angles. Missing matrices inherit
parent orientation or use identity without a parent. 1024 original segment
comparisons (44531c..445556, no hooks) match native output exactly. This API
still requires caller-side preallocation collision/player override and does
not implement model lookup, action binding, attachments or full activation.

Actor resource dependencies can now be resolved natively from CMP using
`messiah_actor_model_chain`. Shared material references address header IDs,
not actor IDs; `messiah_header_model_spec` therefore works without an actor
descriptor. The returned child-to-source plan contains validated borrowed
paths and resource metadata; missing records, invalid paths and cycles fail
before output publication. HALO1442 resolves191->235 (MACHGUN), while Bob1439
resolves only157. `messiah_model_probe --resources Messiah.cmp ACTOR_ID`
prints this plan. File/cache lookup and model loading remain separate work.

`messiah_actor_model_load` now consumes the dependency plan using platform
read/release callbacks. It loads the source DCR/cache before child DCRs,
applies each header's resource scale and preserves inherited material flags.
The result owns all geometry/material bytes independently of callback storage
and temporary source models. Failure releases temporary storage and leaves
the output pointer unchanged. Depth/options remain explicit caller settings;
budgets apply separately to plan and model operations.

Host example: `messiah_model_probe --actor Messiah.cmp 1442 INSTALL_ROOT`.
Its component-wise case-insensitive provider loads .000max caches in explicit
8-bit mode. Actual HALO and Bob models load under sanitizers directly from
actor IDs. This is resource loading, not world activation or PS4 rendering.

World-owned loading: `messiah_world_actor_load` loads a private model and runs
the known parented spawn stages. Ownership resides in a private registry slot,
not the public actor state copied by transactional updates. Actor removal or
registry destruction releases the model after its instance. Failed creation
releases temporary resources; full capacity rejects before file callbacks.
`messiah_model_probe --spawn-pair Messiah.cmp INSTALL_ROOT` verifies real Bob
and HALO resources coexist, the HALO parent-source link is established and
child removal preserves Bob. This uses explicit origin/scene and performs no
action binding, activation or scheduler tick.

World script vector operations now default to the native vector helper with
registry-owned actor variables/position and caller globals; an explicit
external vector callback still overrides that default. This fixes the missing
service exposed by running HALO in the loaded two-actor registry.

The --spawn-pair diagnostic now binds Bob534/HALO294 from the actual animation
archive, evaluates four Bob poses, verifies HALO frame queries follow Bob,
and runs HALO program80 twice at frozen counter0 (4operations/1condition each).
It then removes HALO and validates Bob remains alive. Models and animations
use actual file data; origin, scene token and RNG are explicit probe inputs.
This exercises initial action/resource/parent/script integration, not complete
child lifecycle, original scheduler ordering or script-triggered creation.

HALO branch diagnostics: `--spawn-pair CMP ROOT [COUNTER STATE [VIEW_MODE]]`
uses explicit snapshots. Counter1/state0 follows the same four-operation path;
state10000 opens the next branch, which requires query63 then query79. Query63
now has a world helper: traverse animation-source268 until first type8 actor;
header180bit2 suppresses the result, otherwise negative view mode returns0 and
nonnegative returns mode+1 with32-bit wrap. It rejects stale/cyclic links and
preserves output on failure. The diagnostic supplies view mode explicitly;
query79 (signed global camera-override byte7fddb8) remains unavailable. Native
branch tests and original disassembly support this helper; no new full-original
execution oracle was run for query63. The actual state10000 transition and
camera state must be integrated before claiming normal HALO lifecycle.

Query79 now reads an explicitly initialized shared camera-override byte7fddb8,
ignoring mask and sign-extending0..255 to0..127/-128..-1. Unknown snapshot still
fails. A full-original query oracle passes1024cases; native tests cover unknown
and state preservation. --spawn-pair accepts an optional CAMERA_OVERRIDE_BYTE
after VIEW_MODE. With counter1,state10000,view-1,override0 the HALO diagnostic
reaches Call23 (CMP4680508,mode40,value40), which remains unsupported. Snapshot
support does not implement original camera/state transitions.

Call23 now writes first material flags84d2 and resolves signedword8 (selector1)
into model-instance88 as float. It ignores trailing float12. Material flag
write precedes operand resolution and survives an invalid operand; the old
instance value remains. Full-original handler/resolver oracle4096cases passes.
World script has a default model-instance service and optional external
material_effect override. Shared children now retain refcounted material flags
aliasing source texture0, independent of geometry/cache storage lifetime.
Read live flags through material_get; ModelView.material_flags is initial only.
Dynamic renderer updates/global resource-cache sharing across independent
loads are not implemented. HALO's explicit state/camera diagnostic proceeds
to query6 after Call23; random-state semantics are the next missing service.

Query6 now uses shared script RNG state4f70f4/f8/fc. It performs original4408d0
XOR/add/subtract updates modulo32 and returns the selected byte times100/256.
The animation and CRT AI generators remain separate. State is explicitly
initialized; unknown state fails before consumption. A full-original oracle
passes8192consecutive-draw comparisons, including all state words and all100
output values. --spawn-pair can take RNG0 RNG1 RNG2 after the camera override
snapshot. Using original PE initial words explicitly advances HALO to scalar
operation31 at CMP4680636. No initialization/activation lifecycle is inferred
from those diagnostic snapshots.

Scalar type17/sub31 now consumes the same shared4408d0 RNG as query6. It resolves
source op4 using selector2, rounds source tofloat, and stores source times
(signed-high16(draw)-32768)/65536. This preserves original signed behavior and
rounding. Invalid destinations/sources preserve RNG/output. World dispatch
uses an explicit scalar_random service; generic scalar-only execution still
rejects it. Full original handler/resolvers/RNG comparison passes4096cases;
query6 and CallSub regression oracles also pass. HALO's explicit diagnostic
now reaches vector33 at CMP4680668 after8completed operations.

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

### 2026-11-11: actor attachment and active-list removal

Added messiah_attachment.h/attachment.c and messiah_world_actor_attach. This
implements4479b0 plus its real4465a0/441840 list removal, except449c70 player
release. The caller supplies both original ordered active lists5d25b0/5d25b4;
registry slot order is not substituted. The native world adapter updates these
caller-owned arrays only after all validation/allocation succeeds.

Recovered effects:
- Child268 becomes parent; child230 receives parent's old230; parent230 becomes
  child. Child224 receives low16 mode, but orientation-binding branch tests the
  full signed32 argument, as in original. Positive32768 is not a negative mode.
- Child194 ORs10000; type18d bit10 additionally clears194 bit100. Child60/64/68
  rotation deltas become zero. Speech IDs/countdowns are untouched.
- Negative mode binds child model+4c to parent actor78. Native retains an owner
  token in model_orientation_source; it does not copy a stale orientation matrix.
  Linked model pose evaluation is still unsupported and update_pose returns-4
  for this binding. This checkpoint does not claim rendered attachment.
- Type18d bit8 selects the active list.441840 rewires previous26c/next270 neighbors
  and head, preserving the removed child's own stale link bytes. The core
  snapshot preserves those bytes; world API represents the live list as an array.

Native validation rejects self/cyclic links, invalid indices/handles, duplicate
list entries, inconsistent list types, missing child membership, preexisting
child chains that would be orphaned, exhausted budgets and unsupported player
release before mutation. If child is current player and explicit4f89d0 snapshot
is nonnegative, returns-4 rather than skipping449c70. Full possession, body/feet
geometry transfer44cb, resource activation and action/camera transitions remain
unimplemented. The caller still owns original scheduling/list population.

`tools/check_attachment.py` executes original4479b0,4465a0 and441840 without hooks
for8192cases. Compares complete actor records, both global list heads and model
orientation references. Covers empty companion lists, head/middle/tail removal,
existing parent child, flag variants, full32/low16 mode distinctions and current
player when4f89d0 is negative. The449c70 branch is explicitly excluded.
Evidence: artifacts/attachment-oracle.json.

All13host tests and13ASan/UBSan/LeakSanitizer tests pass. World integration tests
exercise ordered-list removal/insertion, model binding, rotation/state effects,
unchanged speech and subsequent linked-actor speech ticking. Invalid cycles,
duplicates, self attachment, budgets and unsupported player release leave state
unchanged. OpenOrbis static libraries compile. Logs attachment-{host,asan}-tests.log
and attachment-ps4-build.log are local in artifacts/. Tested SELF is preserved;
no new emulator, package or physical-console run is claimed.

### 2026-11-11: bound model pose evaluation

New messiah_world_actor_evaluate_bound_pose samples an attached model using its
model_orientation_source actor's live78 matrix. It feeds the full12floats to the
existing skeletal evaluator, including translation, and produces normal owned
pose matrices usable by messiah_skin_record. It neither follows the source's
own model binding recursively nor substitutes source position18, source effective
orientation, child position or child's action-rotation matrix.

This is a separate model-evaluation stage. The ordinary actor update461aa2 would
replace model+4c with the child's own/action-composed matrix, so update_pose still
rejects attached models; callers must select the bound evaluator at the proper
frame stage. It does not advance the animation clock, blend countdown, apply
root motion or update requested/actual child position. It samples current blend
state through a local playback copy. Ordinary update_pose retains its original
clock/blend behavior through a shared internal pose-evaluation helper.

Original4699e0 temporarily adds/subtracts actor height through the bound matrix
pointer. Float rounding may leave a changed source Y; successful native evaluation
publishes that exact restored Y back to the source. Native failures are atomic
for child state/old poses and the source matrix. Bone rotation overrides and
bounds/view integration remain outside this world API, as before.

Extended tools/check_pose_evaluate.py with --attached: executes complete4479b0
attachment/list removal followed by complete4699e0, without hooks.1024synthetic
cases PASS, plus396cases over99actual Bob animations PASS (one single-row asset
remains unsupported by the existing pose evaluator). Tests compare poses, bound
matrix writeback, root deltas, flags, heights and view poses. Local evidence:
artifacts/bound-pose-oracle.json and bound-pose-bob-oracle.json.

World integration tests attach a real owned actor, use a90degree parent matrix,
then skin a vertex: (1,2,3) becomes(103,202,299), then(113,202,279) after changing
only parent translation. Contrasting child/source positions and action matrices
prove the intended source. Repeated evaluation preserves animation phase and
blend countdown. Missing source, NaN matrix and memory-budget failure preserve
both actors and existing pose allocation. All13normal and13ASan/UBSan/LeakSanitizer
tests pass; OpenOrbis static libraries build. Evidence bound-pose-{host,asan}-
tests.log and bound-pose-ps4-build.log. No interactive rendered-scene/emulator/
physicalPS4 proof is claimed; existing tested SELF remains unchanged.

This supersedes the earlier statement that bound model evaluation itself is
unsupported. Full actor-chain/render scheduling, positive-mode bone attachment,
player release449c70 and the rest of possession still need implementation.


### City1 startup attempt and inline vector initialization (2026-11-11)

The actual level initialization is `InitScene2` in the local original
`MessiahScripts/Stages/scene2.hxx` (called from CharMain for VCurScene2),
matching compiled subroutine2069 / program377. This is distinct from repeatedly
running Bob1439's actor script after diagnostic pose/motion warmup.

Added host `messiah_script_probe --startup SUB_ID INIT_CODE INITIATED_CODE`.
This mode supplies explicit query-result snapshots for104/105, empty inherited
locals and CMP global descriptors. It executes the original compiled program
and decodes InitActor requests, then fails instead of pretending to provide
player startup/restore. It neither runs full global initialization nor infers
menu/save/new-game snapshots. Unknown queries and services still fail.

Reproduce the bounded City1 experiment (exit1 is the unfinished service):

```sh
cmake --build build/native-host --target messiah_script_probe -j 2
build/native-host/messiah_script_probe media/extracted/app/Messiah.cmp --startup 2069 0 0
```

First blocker was type18/sub8 at offset6256996, the inline vector constant for
Gactorangle. Implemented this in the shared ordinary/particle vector resolver:
56-byte operation =32-byte prefix +24-byte serialized payload; original45a150
copies only the first12 payload bytes as raw bits. The obsolete pointer+12 is
ignored, and the remaining12 payload bytes are not copied. Destination retains
existing local/global/CallSub resolution and vector-type/bounds validation.
Invalid lengths/destinations fail before writes. Oracle check_vector now
includes sub8, arbitrary IEEE patterns and parameter destinations:8192cases
PASS against unhooked original45a100/44db10;13/13 host and13/13 sanitized tests
PASS. OpenOrbis asset library builds. The playable SELF was not replaced.

After this fix, snapshots104=0/105=0 execute the vector and reach actual
InitActor1439, special_startup1, sceneS1R4, angles(0,10103,0), no script override
at offset6257052. The probe deliberately stops with no actor created and no
post-command angle adjustment. Implementing this needs the genuine player
startup/restore + scene activation path, not ordinary pending-actor enqueue.
Snapshot104=1/105=0 skips player startup and stops at Call154 LoadPreloadDB.
Snapshot104=0/105=2 skips population and reaches InitSceneSound2/sub2091,
stopping at Call140. These are diagnostic branch probes, not successful starts.
Reports/logs are `artifacts/city1-startup-*`; JSON explicitly says
`startup_complete:false`.

Intro evidence: original scene2 source starts CutScene("intro"), intro speech,
police animation actions and later calls CutSceneEnd/PlayerInput. Native parsing
of actualS1R4 finds INTRO with19position+19target keys over0..1500, and INTRO2
with3+3 keys over0..500. These are track bounds, not assumed wall-clock seconds.
The separate pc/intro.mve probes as Interplay video640x480 plus Interplay DPCM
stereo44100Hz (`city1-intro-media.json`); no movie decoder was integrated.
Mission/intro playback still needs population, frame scheduling, camera, sound
and completion effects connected to live gameplay. No playable intro claim.


## City1 prefix connected to the playable prototype (2026-11-11)

`play_startup.c` runs the actual sub2069 prefix using the scalar interpreter,
owned CMP globals, empty locals and explicit fresh-start queries104/105=0.
Its InitActor callback captures the resolved request and intentionally fails;
the wrapper accepts only that exact stop, not an arbitrary interpreter error.
The output has no borrowed script pointers. Unknown queries/operations,
malformed inputs and budget exhaustion fail without publishing a request.

`play_model.c` consumes this request for model/core lookup and initial renderer
yaw on both graphics backends. Bob-only resources/animation remain explicit;
other actor IDs and X/Z rotations fail rather than silently loading Bob.
The mutation test changes the preceding inline vector in a private CMP copy
and checks the resulting angle changes. Unsupported-prefix/truncated-input
cases fail, input remains immutable, and failure output remains unchanged.

Correction to the earlier blocking description: original45ed70..45edad calls
4450e0 directly using global71530c (position) and715308 (scene). It does not
resolve the inline scene name in this fresh-start branch. Scene selection/loading
precedes this command. The other45ebb0 branch handles an existing save context.
The bridge captures the command only; it implements neither4450e0 nor restore.
The old diagnostic `--startup` remains a failing execution probe. Full world
registration/player lifecycle and continuing into Call154 LoadPreloadDB remain
work ahead; do not report a completed mission or introductory sequence.


### Playable registry/player registration stage

PlayModel now owns a fresh world registry and calls the known constructor
stages through `messiah_world_actor_spawn_parented`, with no parent/matrix,
explicit selected-scene spawn, native scene1 and serial0. It then applies the
fresh-player gate observed at445813/445af9 (no player, header180 bit2 clear)
and uses the already recovered445000 selection operation. Bob is player and
selected handle1; locals count34; header-derived spawn Y adjustment35.
Scale and initial yaw now come from that actor. This does not complete4450e0:
ordered activation lists, action preparation and full frame scheduling remain
missing. Registry position is a constructor snapshot, not prototype live motion.
The script prefix still intentionally stops at InitActor; it must not advance
or apply the command post-write until the remaining services are implemented.


### Live prototype placement/pose bridge

The later play_model_sync bridge replaces the frozen constructor position in
playable mode. It publishes resolved collision center to position0 and previous
changed center to position3; reset initializes all five snapshots. Orientation
is the prototype yaw matrix. Rendering now consumes this state exclusively,
with30-unit center-to-feet offset, and the selected actor owns the local-space
pose buffer/state. Prototype tick remains the animation clock. This does not
claim original world-space bone transforms, action lifecycle, clock stages,
body offsets or full InitActor completion; mission execution remains stopped.


### Initial action preparation connected to playable startup

PlayModel finds actor.current_action in the validated CMP action index and
calls messiah_world_actor_prepare_animation before loading renderer clips.
Bobinitial534 has3groups; explicit prototype RNG1/2/3 selects group0 (51rows,
speed52428). The group-owned sequence feeds PLAY_IDLE and remains alive for
blend references until world destruction. Skeleton and scale validation are
retained. Action lookup/resource errors fail startup rather than reverting to
the old filename. No SpawnAction transition, original clock, sound event or
connection dispatch is introduced. Current_action still534 while prototype
walk/air visuals run; do not advertise a complete action-driven actor yet.


### Playable positive actions and original clock/binding

The initial-only bridge is now extended to actions534/553/572/580, IDs verified
against local aaid.hxx and bobActions.hxx. PlayModel persists its CMP index,
archive and explicit RNG. Requests use messiah_world_actor_spawn_action and
reject original no-ops when the requested ID was not actually selected.
Clock uses actor.actor_flags (not actor.state), core flags and stored events;
then original pose binding advances blend once per eligible prototype tick.
Pose rendering consumes this snapshot without advancing it. Resources remain
cached across rapid transitions to preserve previous-group references.

No original trigger graph, connections, scene activation, full root motion,
physics/cadence or script events are claimed. Clock constraint release and
end rotation return failure rather than silently skipping effects. Transition
may already have committed before a later tick-stage failure; callers stop.
Prototype mode selection passes vertical velocity to distinguish jump/fall.
InitActor/LoadPreloadDB and mission intro remain incomplete.


### Live landing routine and nested state/camera calls

New PlayLanding owns decoded programs2583/2585/2546 and CMP-initialized globals,
borrowing immutable CMP. Top-level parameter0 is immediate588; actor locals
remain owned by the live actor. Queries4 (explicit prototype horizontal-contact
observation), actor queries, State, camera-property writes and SpawnAction are
the only supplied services. Lookup rejects other subroutines; budget1000 and
maxdepth4 bound execution. Failures stop play with earlier effects retained.

This is the real compiled Sub_InAirCheckGround branch, not a hand-written
translation. Tests cover no-ground and ceiling gates (no action/state writes),
normal-state restoration, nested camera clearance100, action588 request and
live cache-backed landing transition. The original camera properties are stored,
not yet applied to the prototype camera renderer. Shared global/actor scheduler,
full BobGen, scene activation and mission intro remain outside this bridge.


## SetFrame (type28, 2026-11-11)

`messiah_script_set_frame_decode` recovers original45b910..45ea56, including
real44d990 operand resolution, signed-int-to-float rounding, custom x86 integer
conversion and low16 wrapping before the unsigned16-bit shift. No animation
length clamp is added. `MessiahScriptCalls.set_frame` is required; the world
adapter writes only owned actor playback phase. Pose binding occurs later.
An absent callback fails rather than silently skipping this operation.

`tools/check_set_frame.py` compares8192 full original-handler executions with
native output, including local/global/CallSub parameters and unusual float bit
patterns. It checks the entire original actor image remains unchanged except
phase at+168. `artifacts/set-frame-oracle.json` records PASS. Playable compiled
sub2672 now uses this service for Bob's wing phase; full original frame/actor
scheduling is not implied.


## Animation completion reaches script queries (2026-11-11)

The clock's `events` word is original actor+180 (see check_animation_clock.py),
the same field queried by `VEndOfAnim`/query1. World and playable pose updates
previously used a separate `animation_events` value without publishing it to
`actor.core.header_flags`, so scripts could miss animation completion.

Both clock adapters now read/write `actor.core.header_flags`; animation_events
is only a diagnostic mirror after an update. A cleared event cannot be restored
from that stale mirror, and other+180 bits are preserved. The playable loop
consumes bit8 after script work/before the next clock, matching461879..461891;
respawn clears it too. World pose update itself does not consume the event:
its caller owns the script/clock ordering, as world_probe already does.

The landing module additionally loads Sub_Jump2641 and Sub_InitFall2637.
`play_jump_run` executes the actual compiled routines with Bob parameters
(counter, downward pull,3,0,0,580), real CMP globals, supplied phase and actor
trigger/end flags. Tests feed the actual BobJump clock completion into2641,
verify32->4 when held, nested2637/580 and32->2 on release after minimum hold,
and stationary minimum-hold movement. This runner is prepared and tested;
its movement is not yet wired into the playable jump controller. Existing
initial jump and flap-entry policy remain prototype behavior.


### Sub_Jump movement integration

`play_model_air_step` now invokes the previously tested2641/2637 runner in
live PC/native jumps. It publishes held-jump and no-direction input bits,
passes the original animation phase and completion field, and forwards Move Y
to the same collision sweep used by flapping. Counter/pull updates and actor
state decide whether to keep572, fall through580, or enter flight with strength-1.
The ground gate, initial pull15 and horizontal/fall physics remain explicitly
prototype; full2626 and wall-angle/global publication are not implemented.
