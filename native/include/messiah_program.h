#ifndef MESSIAH_PROGRAM_H
#define MESSIAH_PROGRAM_H
#include <stddef.h>
#include <stdint.h>

/* Structural links only, not an executing VM. SIZE_MAX denotes no target. */
typedef struct {
    size_t next, field20, field24;
} MessiahCommandLinks;

/* Packed, contiguous 32-byte command records (without argument payloads).
 * Input and output must not overlap. Serialized +20/+24 must be zero.
 * Returns 0 on success, -1 on invalid size/capacity/input. Empty input is valid.
 */
int messiah_program_links(const uint8_t *records, size_t bytes,
                          MessiahCommandLinks *links, size_t capacity);

/* Original scalar conditions1..9/35. Codes1..6 preserve x87 unordered behavior.
 * Returns-1 for unsupported codes or NULL output,0 on success.
 * Codes7/35 return signed raw integer AND;8 tests all right bits;9 tests none.
 * Integer conversion follows original x86 masked shifts, not C casts. */
int messiah_scalar_condition(uint8_t code, float left, float right, int *result);

/* Borrowed original-layout variable tables: 8-byte local/global entries,
 * optional 6-byte call-parameter entries. Counts are entries, not bytes.
 * Keep all buffers alive and at least count*stride bytes long.
 */
typedef struct {
    const uint8_t *locals, *globals, *parameters;
    size_t local_count, global_count, parameter_count;
} MessiahScalarScope;

/* Operand selector must be 1, 2, 4 or 8. Unflagged values are immediates;
 * flagged values encode indices as floats (truncated toward zero).
 * Bounded failure (-1) for invalid references or nonscalar variables.
 * Output is unchanged on failure. Double preserves original int32 values.
 */
int messiah_scalar_resolve(const MessiahScalarScope *scope, uint8_t flags,
                           uint8_t selector, float value, double *result);

/* Original44db10 reference resolution: reads raw +4 bits without scalar
 * interpretation. Immediate call parameters return their raw payload. Indices
 * and buffers are bounded; the result is a token/value, never a host pointer. */
enum { MESSIAH_VARIABLE_IMMEDIATE=0,MESSIAH_VARIABLE_LOCAL=1,MESSIAH_VARIABLE_GLOBAL=2 };
typedef struct {uint32_t bits,index;uint8_t space;} MessiahVariableReference;
int messiah_variable_reference(const MessiahScalarScope *scope,uint8_t flags,
    uint8_t selector,uint16_t index,MessiahVariableReference *reference);
int messiah_variable_bits(const MessiahScalarScope *scope,uint8_t flags,
    uint8_t selector,uint16_t index,uint32_t *bits);

typedef struct {
    uint8_t *locals, *globals;
    const uint8_t *parameters;
    size_t local_count, global_count, parameter_count;
} MessiahMutableScalarScope;
/* Operation type 17: float assignment (8), add/subtract/multiply/divide (10..13).
 * Exactly one operation; no engine service fallback. Unsupported type/opcode,
 * nonscalar destination or invalid reference returns -1 without a write.
 * Immediate call-parameter destinations are currently unsupported.
 */
/* Type17/sub31 uses4408d0 state and source rounded to float before multiplying
 * by (signed_high16-32768)/65536. Explicit RNG, disjoint from scope tables.
 * Invalid scope/operand leaves destination and random state unchanged. */
int messiah_scalar_random_operation(const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope,uint32_t random[3]);
int messiah_scalar_operation(const uint8_t *operation, size_t size,
                             const MessiahMutableScalarScope *scope);

typedef int (*MessiahConditionFn)(void *context, size_t node, int *truth);
typedef int (*MessiahActionFn)(void *context, size_t node, int *value);
/* Callback-driven original command traversal. Actions may have side effects;
 * errors do not roll them back. Callbacks return 0 on success.
 * Links must come from messiah_program_links for these immutable records.
 * Start/returned SIZE_MAX means end. Budget bounds both execution and scans.
 * Conditions and engine services are supplied by the caller, not fabricated.
 */
int messiah_program_run(const uint8_t *records, size_t bytes,
                        const MessiahCommandLinks *links, size_t start,
                        uint8_t level, size_t *budget, void *context,
                        MessiahConditionFn condition, MessiahActionFn action,
                        int *value, size_t *returned);
#endif
