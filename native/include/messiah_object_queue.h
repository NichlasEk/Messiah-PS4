#ifndef MESSIAH_OBJECT_QUEUE_H
#define MESSIAH_OBJECT_QUEUE_H
#include <stddef.h>
#include <stdint.h>
/* Original427870/5b684c list. Handles replace original pointers; object identity
 * must be globally unique across live scenes. Owner is original first argument.
 * Consumer at42a314 and object playback are not implemented by this container. */
typedef struct {
    uint64_t owner,object;
    float position[3];
    uint32_t flags;
    uint8_t position_known;
} MessiahObjectQueueEntry;
typedef struct {
    MessiahObjectQueueEntry *entries;
    size_t count,capacity;
} MessiahObjectQueue;
/* Caller owns storage. First insertion wins by object alone, including owner,
 * flags and position. Duplicate succeeds even at capacity. NULL position means
 * unknown (original leaves allocation bytes untouched), not an actual origin.
 * Copies all float bits without numerical interpretation. -1 invalid storage,
 * -2 capacity; failure preserves queue. No dispatch or ownership transfer. */
int messiah_object_queue_add(MessiahObjectQueue *queue,uint64_t owner,uint64_t object,
    const float position[3],uint32_t flags);
/* Original427920 clears pending list; backing storage stays caller-owned. */
void messiah_object_queue_clear(MessiahObjectQueue *queue);
#endif
