#ifndef MESSIAH_CMP_H
#define MESSIAH_CMP_H
#include <stddef.h>
#include <stdint.h>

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
#endif
