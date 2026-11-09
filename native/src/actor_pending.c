#include "messiah_actor_pending.h"
#include "messiah_collision.h"
#include <math.h>
#include <string.h>

int messiah_actor_pending_create(MessiahPendingActors *pending,uint32_t kind,
    int32_t actor_id,const float position[3],const float angles[3],
    const float matrix[12],uint32_t scene,uint8_t has_script,int32_t script) {
    if (!pending || pending->count>pending->capacity ||
        pending->capacity>SIZE_MAX/sizeof(*pending->entries) ||
        (pending->capacity && !pending->entries)) return -1;
    if (pending->count==pending->capacity) return -2;
    MessiahPendingActor next={0};
    next.kind=kind;next.actor_id=actor_id;next.scene=scene;
    next.has_script=has_script;next.script=script;next.serial=(uint16_t)pending->next_serial;
    if (position) for (unsigned i=0;i<3;++i) {
        if (!isfinite(position[i])) return -1;
        next.position[i]=position[i];
    }
    if (angles) {
        if (messiah_collision_rotation(angles,next.matrix)) return -1;
    } else if (matrix) for (unsigned i=0;i<12;++i) {
        if (!isfinite(matrix[i])) return -1;
        next.matrix[i]=matrix[i];
    }
    memmove(pending->entries+1,pending->entries,pending->count*sizeof(next));
    pending->entries[0]=next;++pending->count;++pending->next_serial;
    return 0;
}
