#ifndef MESSIAH_CMP_H
#define MESSIAH_CMP_H
#include <stddef.h>
#include <stdint.h>
#include "messiah_program.h"

enum { MESSIAH_CMP_PROGRAM = 1, MESSIAH_CMP_COMMAND = 2, MESSIAH_CMP_OPERATION = 3 };
typedef struct {
    uint32_t header[11];
    size_t programs, commands, operations;
} MessiahCmpStats;
/* Events are postorder: operations, containing command, containing program.
 * Offset/length include each record's serialized variable payloads. Count is
 * command count for programs, operation count for commands, zero for operations.
 * Borrowed input stays immutable. Callback nonzero aborts parsing.
 * Events/stats are provisional until the full scan succeeds; discard on error.
 */
typedef int (*MessiahCmpVisitor)(void *context, unsigned kind, size_t offset,
                                 size_t length, uint32_t count);
/* No allocation or execution. Strict EOF; returns 0 on success, -1 on error. */
int messiah_cmp_scan(const uint8_t *data, size_t size, MessiahCmpStats *stats,
                     MessiahCmpVisitor visitor, void *context);

typedef struct { size_t offset, length; } MessiahCmpSpan;
typedef struct {
    MessiahCmpSpan serialized;
    size_t first_operation, operation_count;
} MessiahCmpCommand;
typedef struct {
    /* Caller-owned nonoverlapping arrays; records capacity is command_capacity*32. */
    uint8_t *records;
    MessiahCommandLinks *links;
    MessiahCmpCommand *commands;
    MessiahCmpSpan *operations;
    size_t command_capacity, operation_capacity;
    /* Outputs; valid only on success or -2 (capacity query). */
    size_t command_count, operation_count;
    MessiahCmpSpan serialized;
} MessiahCmpProgram;
/* Select zero-based program ordinal from scan order. Validates the whole file.
 * 0: populated, -1: invalid input/program, -2: insufficient capacity (counts valid).
 * Zero-initialized output can query sizes. Input remains borrowed for payload
 * spans. Discard partially written arrays on failure. No operation execution.
 */
int messiah_cmp_load_program(const uint8_t *data, size_t size, size_t ordinal,
                             MessiahCmpProgram *program);
#endif
