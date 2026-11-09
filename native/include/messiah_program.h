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
#endif
