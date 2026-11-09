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
#endif
