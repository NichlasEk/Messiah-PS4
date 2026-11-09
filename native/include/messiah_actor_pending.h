#ifndef MESSIAH_ACTOR_PENDING_H
#define MESSIAH_ACTOR_PENDING_H
#include <stddef.h>
#include <stdint.h>
/* New pending actor records from original440cf0. Scene is an owned token,
 * never an original pointer. Saved actor state and attachments are separate. */
typedef struct {
    float position[3],matrix[12];
    uint32_t kind;
    int32_t actor_id;
    uint32_t scene;
    int32_t script;
    uint16_t serial;
    uint8_t has_script;
} MessiahPendingActor;
typedef struct {
    MessiahPendingActor *entries;
    size_t count,capacity;
    uint32_t next_serial;
} MessiahPendingActors;
/* Prepend a new pending actor. Angles take precedence over matrix; both absent
 * preserves original zero matrix. Absent position gives zero. Serial stores
 * low16 bits of old counter; counter advances with u32 wrap. has_script retains
 * the caller byte. 0 success, -1 invalid/nonfinite, -2 capacity. Atomic failure.
 * Input arrays may point into existing entries. Does not instantiate an actor,
 * require a loaded scene, or execute scripts. No implicit identity transform. */
int messiah_actor_pending_create(MessiahPendingActors *pending,uint32_t kind,
    int32_t actor_id,const float position[3],const float angles[3],
    const float matrix[12],uint32_t scene,uint8_t has_script,int32_t script);
#endif
