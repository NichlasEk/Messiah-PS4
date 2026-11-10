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
/* First header record matching unsigned ID, including its 542-byte prefix
 * and variable payload. Full CMP validation; unchanged output on error. */
int messiah_cmp_find_header(const uint8_t *data,size_t size,uint16_t id,MessiahCmpSpan *header);

/* Section0 sound table copied by original4b2ebb directly to717c78. Each
 * record is264bytes; file order is the sound ID. Legacy pointer slots remain
 * serialized and must not be dereferenced. Whole CMP validates before output. */
int messiah_cmp_sounds(const uint8_t *data,size_t size,MessiahCmpSpan *table,
    size_t *count);

/* Section1 packed516-byte particle templates, original4b2ed4. File order is
 * the runtime template index. Borrowed serialized bytes contain legacy pointer
 * slots: do not dereference them or use this immutable table as instance state.
 * Full CMP validation; outputs disjoint and unchanged on failure. */
int messiah_cmp_particles(const uint8_t *data,size_t size,MessiahCmpSpan *table,
    size_t *count);
/* Section2 light templates, original4b32e0: count packed103-byte records in
 * file order. Validates entire CMP; returns borrowed table span and count.
 * Serialized template ID+4 is preserved, not used to reorder the table.
 * 0 success,-1 invalid; outputs unchanged on failure and must be disjoint. */
int messiah_cmp_lights(const uint8_t *data,size_t size,MessiahCmpSpan *table,
    size_t *count);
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
typedef struct {
    size_t owner_offset, variable_offset;
    uint32_t variable_count, owner_kind, owner_index;
} MessiahCmpProgramInfo;
/* owner_kind: 5 = header-5 record, 6 = header-6 record (inherits caller scope),
 * 0 = global record. variable_offset points at count*8 raw descriptors; extra
 * vector payloads follow, and are not automatically relocated.
 */
int messiah_cmp_program_info(const uint8_t *data, size_t size, size_t ordinal,
                             MessiahCmpProgramInfo *info);
/* First matching active header-6 record, matching original u16 ID lookup. */
int messiah_cmp_find_subroutine(const uint8_t *data,size_t size,uint16_t id,size_t *ordinal);
typedef struct {
    size_t descriptor_offset, program_ordinal, header_offset, header_payload_size;
    uint16_t header_id, field8, field10;
    int16_t actor_id;
} MessiahCmpActor;
/* Resolve first signed actor ID (+6) and its unsigned header ID (+4).
 * Header span is 542 bytes followed by header_payload_size bytes. Fields8/10
 * retain raw u16 values pending complete state/action initialization.
 * Whole CMP must validate; -1 missing/invalid, output unchanged on failure. */
int messiah_cmp_find_actor(const uint8_t *data,size_t size,int32_t id,MessiahCmpActor *actor);
/* Original440650 descriptor lookup without requiring a model/header resource.
 * Script-only actor definitions are valid. Full scan; preserves output on error. */
int messiah_cmp_find_actor_program(const uint8_t *data,size_t size,int32_t id,size_t *ordinal);
typedef struct {
    size_t record_offset, members_offset;
    uint32_t member_count, class_mask;
    uint16_t id;
    uint8_t type;
} MessiahCmpAction;
/* Section4 action/list index. Validates entire CMP before publishing records.
 * Caller arrays/count must not overlap input or one another.
 * -2 capacity query sets count, -1 leaves outputs unchanged, 0 success. */
int messiah_cmp_actions(const uint8_t *data,size_t size,MessiahCmpAction *actions,
    size_t capacity,size_t *count);
/* Original VActionList matching stage after its right operand is resolved.
 * Current action is runtime actor+182, not an inferred initial-action ID.
 * Returns0 success with query ID on match/0 on miss; -1 malformed/missing data.
 * Class mask is needed only for filtered members of type255 lists. Empty outer
 * lists, missing references and unterminated spans are rejected; output unchanged.
 * The index and borrowed input must remain valid and unmodified during use. */
int messiah_cmp_action_match(const uint8_t *data,size_t size,const MessiahCmpAction *actions,
    size_t count,uint16_t query_id,uint16_t current_action,uint32_t actor_class,int32_t *value);
#endif
