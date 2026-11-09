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

/* Original scalar condition codes 1..6. Preserve x87 unordered behavior.
 * Returns -1 for unsupported codes or NULL output, 0 on success.
 */
int messiah_scalar_condition(uint8_t code, float left, float right, int *result);
#endif
