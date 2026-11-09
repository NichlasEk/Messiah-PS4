#ifndef MESSIAH_AI_H
#define MESSIAH_AI_H
#include <stddef.h>
#include <stdint.h>
/* Owned original-layout AI and initial group records. Runtime pointer slots
 * are zero, never serialized/host pointers. group is owned inline; the original
 * +0x17a pointer is represented by this member, not by bytes in record.
 * Initial constructor state only: no linked actors, target acquisition or tick. */
typedef struct {
    uint8_t record[444];
    uint8_t group[64];
    uint32_t valid;
} MessiahAIState;
/* Header >=542 bytes; caller supplies the serial allocated by its world.
 * Returns 0 for an AI-bearing actor (header type bits 0x18), 1 for no AI,
 * -1 invalid. Both nonzero results preserve output. No global counter effects. */
int messiah_ai_init(const void *header,size_t size,uint32_t serial,MessiahAIState *out);
/* Caller-owned world list, in original traversal order. SIZE_MAX ends links.
 * Every world-list entry must have valid AI, as in the original AI list.
 * References are indices, never raw pointers. */
typedef struct {
    const MessiahAIState *ai;
    uint32_t flags;
    uint8_t type;
    size_t attached_next,group_next;
} MessiahAIWorldActor;
typedef struct { int32_t health,strength,balance; } MessiahAIGroupStats;
/* Original 4b8530/4b8660 group calculations, including 4b8590 attachments.
 * leader's group+0 is the original divisor count; group+0x18 is distance.
 * budget bounds all visited actors, including repeated attachment visits.
 * 0 success; -1 invalid/divide fault/nonfinite; -2 exhausted budget.
 * Outputs and the supplied world remain unchanged on failure. No AI tick. */
int messiah_ai_group_statistics(const MessiahAIWorldActor *world,size_t count,
    size_t leader,size_t budget,MessiahAIGroupStats *out);
#endif
