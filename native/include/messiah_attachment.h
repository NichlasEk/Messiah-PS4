#ifndef MESSIAH_ATTACHMENT_H
#define MESSIAH_ATTACHMENT_H
#include <stddef.h>
#include <stdint.h>
/* Caller-owned snapshots. All links are array indices; SIZE_MAX means NULL.
 * orientation_source represents model+4c's actor-matrix reference, not a copy.
 * previous/next are original26c/270 and remain stale on the removed actor,
 * exactly as441840; only list neighbors/head are updated. */
typedef struct {
    size_t attached, source, previous, next, orientation_source;
    uint32_t state;
    uint16_t mode;
    uint8_t type;
    float rotation_delta[3];
} MessiahAttachmentActor;
/* Original4479b0 +4465a0 +441840, except449c70 player release. If child is the
 * current player and player_attachment>=0, returns-4 before any mutation.
 * heads[0/1] are ordered active lists selected by type bit8. Requires child in
 * its list and not in any attachment chain. Rejects malformed lists/chains,
 * duplicate membership, self/cyclic attachment. budget bounds actor count.
 * Return0 success,-1 invalid,-2 budget,-4 unsupported player release; atomic.
 * No pose evaluation, body transfer, activation or full possession implied. */
int messiah_attachment_apply(MessiahAttachmentActor *actors,size_t count,
    size_t heads[2],size_t parent,size_t child,int32_t mode,size_t player,
    int32_t player_attachment,size_t budget);
#endif
