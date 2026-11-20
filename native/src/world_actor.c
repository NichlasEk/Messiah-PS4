#include "messiah_world_actor.h"
#include "messiah_pose.h"
#include "messiah_attachment.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>
struct MessiahWorldActionResource {
    MessiahActionAnimations resources;
    uint8_t record[52];
    struct MessiahWorldActionResource *next;
};
typedef struct CameraResource {
    uint32_t scene;size_t count,key_count;
    MessiahCameraSequence *sequences;MessiahCameraKey *keys;
    struct CameraResource *next;
} CameraResource;
typedef struct CameraCommand {
    uint64_t token;size_t index,name_size;uint8_t *name;
    struct CameraCommand *next;
} CameraCommand;
typedef struct { uint64_t handle;MessiahWorldActor state;MessiahModel *owned_model; } Slot;
struct MessiahWorldActors {
    size_t count,capacity;uint64_t next;
    MessiahWorldCollisionCarry collision;
    MessiahSceneObjectRegistry scene_objects;
    MessiahGameState game;
    MessiahWorldPlayer player;
    MessiahWorldCamera camera;uint8_t camera_valid;
    CameraResource *camera_resources,*camera_selected;
    size_t camera_resource_bytes,camera_sequence;
    uint32_t camera_player_scene;
    CameraCommand *camera_commands;size_t camera_command_bytes;
    MessiahKeyboard keyboard;
    uint32_t scene_sound_pending,scene_sound_gate;
    float ambient[3];
    float input_axes[3];
    uint32_t input_buttons,previous_input_buttons;
    MessiahWorldAI ai;
    MessiahWorldNearby nearby;
    void *audio_context;void (*audio_removed)(void *,uint64_t);
    Slot slots[];
};
static size_t attachment_index(const uint64_t *handles,size_t count,uint64_t handle) {
    for (size_t i=0;i<count;++i) if (handles[i]==handle) return i;
    return SIZE_MAX;
}
int messiah_world_actor_attach(MessiahWorldActors *w,uint64_t parent,uint64_t child,
    int32_t mode,int32_t player_attachment,MessiahWorldActiveList active[2],size_t budget) {
    if (!w || !active || !parent || !child || parent==child) return -1;
    if (w->count>budget) return -2;
    if (!w->count || w->count>SIZE_MAX/sizeof(MessiahAttachmentActor) ||
        w->count>SIZE_MAX/sizeof(uint64_t)) return -1;
    for (unsigned k=0;k<2;++k)
        if (active[k].count>w->count || (active[k].count && !active[k].handles)) return -1;
    MessiahAttachmentActor *records=calloc(w->count,sizeof *records);
    uint64_t *handles=malloc(w->count*sizeof *handles);
    if (!records || !handles) {free(records);free(handles);return -3;}
    size_t n=0,heads[2]={SIZE_MAX,SIZE_MAX};int rc=-1;
    for (size_t i=0;i<w->capacity;++i) if (w->slots[i].handle) handles[n++]=w->slots[i].handle;
    size_t p=attachment_index(handles,n,parent),c=attachment_index(handles,n,child);
    if (p==SIZE_MAX || c==SIZE_MAX) goto done;
    if (w->player.player && attachment_index(handles,n,w->player.player)==SIZE_MAX) goto done;
    for (size_t i=0;i<n;++i) {
        MessiahWorldActor *a=messiah_world_actor_get(w,handles[i]);
        records[i].attached=attachment_index(handles,n,a->attached_next);
        records[i].source=attachment_index(handles,n,a->animation_source);
        records[i].orientation_source=attachment_index(handles,n,a->model_orientation_source);
        if ((a->attached_next && records[i].attached==SIZE_MAX) ||
            (a->animation_source && records[i].source==SIZE_MAX) ||
            (a->model_orientation_source && records[i].orientation_source==SIZE_MAX)) goto done;
        records[i].previous=records[i].next=SIZE_MAX;
        records[i].state=a->actor.state;records[i].type=a->actor.core.type;
        records[i].mode=a->attachment_mode;
        memcpy(records[i].rotation_delta,a->rotation_delta,12);
    }
    for (unsigned k=0;k<2;++k) {
        size_t previous=SIZE_MAX;
        for (size_t j=0;j<active[k].count;++j) {
            size_t i=attachment_index(handles,n,active[k].handles[j]);
            if (i==SIZE_MAX) goto done;
            /* Reject duplicates before constructing links, including heads. */
            for (unsigned l=0;l<=k;++l)
                for (size_t m=0;m<(l==k?j:active[l].count);++m)
                    if (active[l].handles[m]==handles[i]) goto done;
            if (!j) heads[k]=i;
            else records[previous].next=i;
            records[i].previous=previous;previous=i;
        }
    }
    rc=messiah_attachment_apply(records,n,heads,p,c,mode,
        attachment_index(handles,n,w->player.player),player_attachment,budget);
    if (rc) goto done;
    MessiahWorldActor *pa=messiah_world_actor_get(w,parent),*ca=messiah_world_actor_get(w,child);
    pa->attached_next=child;
    ca->attached_next=records[c].attached==SIZE_MAX?0:handles[records[c].attached];
    ca->animation_source=parent;ca->attachment_mode=records[c].mode;
    ca->actor.state=records[c].state;
    memcpy(ca->rotation_delta,records[c].rotation_delta,12);
    ca->model_orientation_source=records[c].orientation_source==SIZE_MAX?0:handles[records[c].orientation_source];
    for (unsigned k=0;k<2;++k)
        for (size_t j=0;j<active[k].count;++j)
            if (active[k].handles[j]==child) {
                memmove(active[k].handles+j,active[k].handles+j+1,
                    (active[k].count-j-1)*sizeof(uint64_t));
                --active[k].count;break;
            }
done:
    free(records);free(handles);return rc;
}
int messiah_world_actor_step_speech(MessiahWorldActors *w,uint64_t root,size_t budget) {
    if (!w || !root) return -1;
    uint64_t handle=root;size_t count=0;
    while (handle) {
        MessiahWorldActor *a=messiah_world_actor_get(w,handle);
        if (!a) return -1;
        if (count>=budget || count>=w->count) return -2;
        ++count;handle=a->attached_next;
    }
    for (handle=root;handle;) {
        MessiahWorldActor *a=messiah_world_actor_get(w,handle);
        messiah_sound_speech_tick(&a->speech,1);
        handle=a->attached_next;
    }
    return 0;
}
const MessiahSceneObjectRegistry *messiah_world_scene_objects(const MessiahWorldActors *w) {
    return w?&w->scene_objects:NULL;
}
int messiah_world_scene_objects_register(MessiahWorldActors *w,uint32_t scene,
    MessiahSceneObjectRegistration *objects,size_t count,size_t budget,size_t *added) {
    return w?messiah_scn_objects_register(&w->scene_objects,scene,objects,count,budget,added):-1;
}
int messiah_world_scene_objects_remove(MessiahWorldActors *w,uint32_t scene) {
    return w?messiah_scn_objects_remove(&w->scene_objects,scene):-1;
}
int messiah_world_scene_object_candidates(MessiahWorldActors *w,uint64_t actor,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,size_t budget,
    uint8_t *slots,size_t capacity,size_t *count) {
    MessiahWorldActor *a=messiah_world_actor_get(w,actor);
    if (!a) return -1;
    return messiah_scn_object_candidates(&w->scene_objects,scenes,scene_count,
        a->animation_ready?a->action_record[2]:-1,budget,slots,capacity,count);
}
int messiah_world_scene_object_select(MessiahWorldActors *w,uint64_t actor,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,
    const float origin[3],const float facing[3],int32_t mode,
    size_t lookup_budget,size_t rank_budget,MessiahSceneObjectAim *aim) {
    MessiahWorldActor *a=messiah_world_actor_get(w,actor);
    if (!a) return -1;
    return messiah_scn_object_select(&w->scene_objects,scenes,scene_count,
        a->animation_ready?a->action_record[2]:-1,origin,facing,mode,lookup_budget,rank_budget,aim);
}
int messiah_world_scene_object_interact(MessiahWorldActors *w,uint64_t actor,
    const MessiahSceneObjectSnapshot *scenes,size_t scene_count,
    const float origin[3],const float facing[3],const float reference[3],int32_t mode,
    size_t lookup_budget,size_t rank_budget,MessiahSceneObjectAim *aim,
    MessiahWorldObjectTarget *target) {
    MessiahWorldActor *a=messiah_world_actor_get(w,actor);
    if (!a || !aim || !target || aim->selected!=SIZE_MAX) return -1;
    MessiahSceneObjectAim selection=*aim;
    int rc=messiah_world_scene_object_select(w,actor,scenes,scene_count,origin,facing,
        mode,lookup_budget,rank_budget,&selection);
    if (rc) return rc;
    if (selection.selected==SIZE_MAX) return 1;
    uint32_t scene=w->scene_objects.scene[selection.selected];
    uint32_t object=w->scene_objects.object[selection.selected];
    const float *position=NULL;
    for (size_t i=0;i<scene_count;++i) if (scenes[i].scene==scene)
        for (size_t j=0;j<scenes[i].count;++j) if (scenes[i].objects[j].token==object)
            position=scenes[i].positions[j];
    if (!position) return -4;
    MessiahWorldActor *linked=NULL;
    if (a->animation_source && !(linked=messiah_world_actor_get(w,a->animation_source))) return -4;
    MessiahWorldObjectTarget next=*target;
    if (messiah_scn_object_frame(position,reference,next.matrix)) return -1;
    memcpy(next.point,position,sizeof next.point);next.radius=150;
    a->nearby_selected=0;a->actor.actor_flags&=~8u;
    if (linked) {linked->nearby_selected=0;linked->actor.actor_flags&=~8u;linked->runtime_field138=0;}
    if (a->selected_object_scene==scene && a->selected_object==object)
        a->runtime_flags186&=(uint16_t)~0x200u;
    else {a->selected_object_scene=scene;a->selected_object=object;a->runtime_flags186|=0x200;}
    a->runtime_flags186|=0x480;
    *target=next;*aim=selection;return 0;
}
const MessiahGameState *messiah_world_game(const MessiahWorldActors *w) {
    return w?&w->game:NULL;
}
int messiah_world_cheats_set(MessiahWorldActors *w,const uint32_t codes[3]) {
    return w?messiah_game_cheats_set(&w->game,codes):-1;
}
int messiah_world_cheat_query(MessiahWorldActors *w,int16_t id,int32_t mask,int32_t *value) {
    return w?messiah_game_cheat_query(&w->game,id,mask,value):-1;
}
int messiah_world_ai_vision_set(MessiahWorldActors *w,uint8_t enabled) {
    return w?messiah_game_ai_vision_set(&w->game,enabled):-1;
}
int messiah_world_cheat_keys_set(MessiahWorldActors *w,uint32_t value) {
    return w?messiah_game_cheat_keys_set(&w->game,value):-1;
}
int messiah_world_keyboard_prepare(MessiahWorldActors *w,const uint8_t mode[256],int32_t suppressed) {
    return w?messiah_keyboard_prepare(&w->keyboard,mode,suppressed):-1;
}
void messiah_world_input_axes(MessiahWorldActors *world,float turn,float forward,float side) {
    if (!world) return;
    world->input_axes[0]=turn;
    world->input_axes[1]=forward;
    world->input_axes[2]=side;
}
int messiah_world_axis_query(const MessiahWorldActors *world,int16_t id,float *value) {
    if (!world || !value || id<54 || id>56) return -1;
    *value=world->input_axes[id-54];
    return 0;
}
void messiah_world_input_step(MessiahWorldActors *world,uint32_t buttons) {
    if (!world) return;
    world->previous_input_buttons=world->input_buttons;
    world->input_buttons=buttons;
}
int messiah_world_input_query(const MessiahWorldActors *world,int16_t query,int32_t mask,int32_t *value) {
    if (!world || !value || (query!=53 && query!=78)) return -1;
    uint32_t buttons=query==53?world->input_buttons:world->previous_input_buttons;
    *value=(int32_t)(buttons & (uint32_t)mask);
    return 0;
}
int messiah_world_keyboard_step(MessiahWorldActors *w,const uint8_t raw[256]) {
    return w?messiah_keyboard_step(&w->keyboard,raw):-1;
}
int messiah_world_key_query(const MessiahWorldActors *w,int32_t index,int32_t *value) {
    return w?messiah_keyboard_query(&w->keyboard,index,value):-1;
}
int messiah_world_random_set(MessiahWorldActors *w,const uint32_t words[3]) {
    return w?messiah_game_random_set(&w->game,words):-1;
}
int messiah_world_scalar_random(MessiahWorldActors *w,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope) {
    if (!w || !(w->game.valid&MESSIAH_GAME_SCRIPT_RANDOM)) return -1;
    return messiah_scalar_random_operation(op,size,scope,w->game.script_random);
}
int messiah_world_random_query(MessiahWorldActors *w,int32_t *value) {
    return w?messiah_game_random_query(&w->game,value):-1;
}
int messiah_world_camera_override_set(MessiahWorldActors *w,uint8_t value) {
    return w?messiah_game_camera_override_set(&w->game,value):-1;
}
int messiah_world_bind_initiated(MessiahWorldActors *w,const MessiahGameState *startup) {
    uint32_t required=MESSIAH_GAME_INITIATED_FLAGS|MESSIAH_GAME_LAST_SCRIPT_FLAG;
    if (!w || !startup || (startup->valid&required)!=required) return -1;
    return messiah_game_initiated_set(&w->game,startup->initiated_flags,startup->last_script_flag);
}
int messiah_world_script_initiated(MessiahWorldActors *w,int16_t bit) {
    return w?messiah_game_script_initiated(&w->game,bit):-1;
}
const float *messiah_world_ambient(const MessiahWorldActors *world) {
    return world?world->ambient:NULL;
}
int messiah_world_set_ambient(MessiahWorldActors *world,const double rgb[3]) {
    if (!world || !rgb) return -1;
    float result[3];
    for (unsigned i=0;i<3;++i) {
        result[i]=(float)((long double)rgb[i]*(1.0f/255.0f));
        if (!isfinite(result[i])) return -1;
    }
    memcpy(world->ambient,result,sizeof result);
    return 0;
}
int messiah_world_begin_level_loop(MessiahWorldActors *w) {
    if (!w) return -1;
    /* Original 443fe8..444009 publishes both latches and sets VGameCounter. */
    w->scene_sound_gate=w->scene_sound_pending=1;
    return messiah_game_counter_set(&w->game,2);
}
int messiah_world_take_scene_sound_init(MessiahWorldActors *w,int32_t *value) {
    if (!w || !value) return -1;
    *value=(int32_t)w->scene_sound_pending;
    w->scene_sound_gate=w->scene_sound_pending=0;
    return 0;
}
int messiah_world_counter_set(MessiahWorldActors *w,uint32_t counter) {
    return w?messiah_game_counter_set(&w->game,counter):-1;
}
int messiah_world_counter_advance(MessiahWorldActors *w) {
    return w?messiah_game_counter_advance(&w->game):-1;
}
const MessiahWorldCollisionCarry *messiah_world_collision_carry(const MessiahWorldActors *w) {
    return w?&w->collision:NULL;
}
static void carry_into(const MessiahWorldCollisionCarry *carry,MessiahCollisionMove *move) {
    move->sweep.upper=carry->fraction;
    move->sweep.scale=carry->scale;
    memcpy(move->sweep.normal,carry->normal,sizeof carry->normal);
    move->sweep.response_marker=carry->response_marker;
}
static void carry_from(MessiahWorldCollisionCarry *carry,const MessiahCollisionMove *move) {
    carry->fraction=move->sweep.upper;
    carry->scale=move->sweep.scale;
    memcpy(carry->normal,move->sweep.normal,sizeof carry->normal);
    carry->response_marker=move->sweep.response_marker;
    memcpy(carry->start,move->sweep.start,sizeof carry->start);
    carry->contacts=move->contacts;
}
static void release(MessiahWorldActor *a) {
    messiah_model_instance_destroy(a->model_instance);
    free(a->poses);free(a->ai_timers.entries);
    while (a->action_resources) {
        MessiahWorldActionResource *next=a->action_resources->next;
        free(a->action_resources->resources.parts);free(a->action_resources->resources.groups);
        free(a->action_resources);a->action_resources=next;
    }
    free(a->actor.variables.data);memset(a,0,sizeof *a);
}
int messiah_world_actors_create(size_t capacity,size_t limit,MessiahWorldActors **out) {
    if (!out || !capacity || capacity>(SIZE_MAX-sizeof(MessiahWorldActors))/sizeof(Slot)) return -1;
    size_t bytes=sizeof(MessiahWorldActors)+capacity*sizeof(Slot);
    if (bytes>limit) return -2;
    MessiahWorldActors *w=calloc(1,bytes);if (!w) return -3;
    for (unsigned i=0;i<3;++i) w->ambient[i]=1;
    w->capacity=capacity;w->next=1;*out=w;return 0;
}
int messiah_world_audio_sink(MessiahWorldActors *w,void *context,void (*removed)(void *,uint64_t)) {
    if (!w || (w->audio_removed && w->audio_context!=context)) return -1;
    w->audio_context=removed?context:NULL;w->audio_removed=removed;return 0;
}
void messiah_world_actors_destroy(MessiahWorldActors *w) {
    if (!w) return;
    for (size_t i=0;i<w->capacity;++i) if (w->slots[i].handle) {
        if(w->audio_removed)w->audio_removed(w->audio_context,w->slots[i].handle);
        release(&w->slots[i].state);messiah_model_destroy(w->slots[i].owned_model);
    }
    if(w->audio_removed)w->audio_removed(w->audio_context,0);
    while (w->camera_resources) {
        CameraResource *r=w->camera_resources;w->camera_resources=r->next;
        free(r->sequences);free(r->keys);free(r);
    }
    while (w->camera_commands) {
        CameraCommand *c=w->camera_commands;w->camera_commands=c->next;free(c->name);free(c);
    }
    free(w->ai.queue.entries);free(w);
}
MessiahWorldActor *messiah_world_actor_get(MessiahWorldActors *w,uint64_t handle) {
    if (!w || !handle) return NULL;
    for (size_t i=0;i<w->capacity;++i) if (w->slots[i].handle==handle) return &w->slots[i].state;
    return NULL;
}
const MessiahWorldPlayer *messiah_world_player(const MessiahWorldActors *w) {
    return w?&w->player:NULL;
}
static int player_chain_validate(MessiahWorldActors *w,uint64_t handle,size_t *budget) {
    size_t count=0;
    while (handle) {
        if (count++>=w->count) return -1;
        MessiahWorldActor *a=messiah_world_actor_get(w,handle);
        if (!a) return -1;
        if (!*budget) return -2;
        --*budget;handle=a->attached_next;
    }
    return 0;
}
static void player_chain_flags(MessiahWorldActors *w,uint64_t handle,int set) {
    while (handle) {
        MessiahWorldActor *a=messiah_world_actor_get(w,handle);
        if (set) a->actor.core.header_flags|=2;
        else a->actor.core.header_flags&=(uint16_t)~2u;
        handle=a->attached_next;
    }
}
int messiah_world_player_select(MessiahWorldActors *w,uint64_t handle,size_t budget) {
    if (!messiah_world_actor_get(w,handle)) return -1;
    MessiahWorldActor *old=messiah_world_actor_get(w,w->player.selected);
    if (w->player.selected && !old) return -1;
    uint64_t previous=old && !(old->actor.header_class&0x10)?w->player.selected:0;
    int rc=player_chain_validate(w,previous,&budget);
    if (!rc) rc=player_chain_validate(w,handle,&budget);
    if (rc) return rc;
    player_chain_flags(w,previous,1);
    player_chain_flags(w,handle,0);
    w->player.player=handle;w->player.selected=handle;return 0;
}
int messiah_world_camera_source_finish(MessiahWorldActors *w,uint64_t handle,
    uint8_t debug_enabled,uint8_t up,uint8_t down,MessiahCameraState *properties,size_t budget) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !properties) return -1;
    float position[3];memcpy(position,a->position.positions[0],sizeof position);
    if (debug_enabled) {
        if (up) position[1]=(float)((long double)position[1]+69.0L);
        if (down) position[1]=(float)((long double)position[1]-69.0L);
    }
    for (unsigned i=0;i<3;++i) if (!isfinite(position[i])) return -1;
    MessiahCameraState next=*properties;
    if (a->actor.runtime_id>=0) {
        if (a->attached_next==w->player.player && a->ai_category==2) {
            next.angle=-512;next.distance=0;next.target_angle=0;next.target_distance=0;
            next.valid|=MESSIAH_CAMERA_PAIR|MESSIAH_CAMERA_TARGET_PAIR;
        }
        int rc=messiah_world_player_select(w,handle,budget);
        if (rc) return rc;
    }
    memcpy(a->position.positions[0],position,sizeof position);
    memcpy(w->player.camera_actor_position,position,sizeof position);
    w->player.camera_actor_position_valid=1;*properties=next;return 0;
}
const MessiahWorldCamera *messiah_world_camera(const MessiahWorldActors *w) {
    return w && w->camera_valid?&w->camera:NULL;
}
int messiah_world_camera_restore(MessiahWorldActors *w,const MessiahWorldCamera *camera) {
    if (!w || !camera) return -1;
    w->camera=*camera;w->camera_valid=1;w->camera_selected=NULL;return 0;
}
int messiah_world_camera_yaw_set(MessiahWorldActors *w,float yaw) {
    if (!w || !w->camera_valid || !isfinite(yaw)) return -1;
    w->camera.source_yaw=yaw;w->camera.source_yaw_known=1;return 0;
}
int messiah_world_camera_timeline_begin(MessiahWorldActors *w,
    const float position_bounds[2],const float target_bounds[2],const MessiahCameraMotion *main_camera) {
    if (!w || !w->camera_valid) return -1;
    MessiahCameraTimeline timeline;
    if (messiah_camera_timeline_begin(position_bounds,target_bounds,main_camera,&timeline)) return -1;
    w->camera.timeline=timeline;w->camera.timeline_known=1;w->camera_selected=NULL;return 0;
}
int messiah_world_camera_sequences_load(MessiahWorldActors *w,uint32_t scene,
    const Messiah3dx *view,size_t budget,size_t memory_limit) {
    if (!w || !scene || !view || !view->data || view->size<128) return -1;
    for (CameraResource *r=w->camera_resources;r;r=r->next) if (r->scene==scene) return -1;
    size_t count=view->data[28]+((size_t)view->data[29]<<8);
    size_t keys=count?(view->data[30]+((size_t)view->data[31]<<8)):0;
    size_t bytes=sizeof(CameraResource)+count*sizeof(MessiahCameraSequence)+keys*sizeof(MessiahCameraKey);
    if (w->camera_resource_bytes>memory_limit || bytes>memory_limit-w->camera_resource_bytes) return -2;
    CameraResource *r=calloc(1,sizeof *r);if (!r) return -3;
    r->sequences=count?calloc(count,sizeof *r->sequences):NULL;
    r->keys=keys?calloc(keys,sizeof *r->keys):NULL;
    int rc=-3;
    if ((count && !r->sequences) || (keys && !r->keys)) goto fail;
    rc=messiah_3dx_camera_sequences(view,r->sequences,count,r->keys,keys,&r->count,&r->key_count,budget);
    if (rc) goto fail;
    r->scene=scene;r->next=w->camera_resources;w->camera_resources=r;w->camera_resource_bytes+=bytes;return 0;
fail:
    free(r->sequences);free(r->keys);free(r);return rc;
}
int messiah_world_camera_sequence_begin(MessiahWorldActors *w,uint64_t actor,
    const uint8_t *name,size_t name_size,size_t *index,uint8_t *matched,
    const MessiahCameraMotion *main_camera,size_t budget) {
    MessiahWorldActor *a=messiah_world_actor_get(w,actor);
    MessiahWorldActor *player=w?messiah_world_actor_get(w,w->player.player):NULL;
    if (!a || !player || !w->camera_valid || !index || !matched) return -1;
    CameraResource *r=w->camera_resources;
    for (;r && r->scene!=a->scene;r=r->next) {if (!budget) return -2;--budget;}
    if (!r) return -4;
    size_t selected=*index;uint8_t found;MessiahCameraTimeline timeline;
    int rc=messiah_camera_sequence_select(r->sequences,r->count,name,name_size,budget,&selected,&found);
    if (rc) return rc;
    MessiahCameraSequence *sequence=&r->sequences[selected];
    if (messiah_camera_timeline_begin(sequence->position_bounds,sequence->target_bounds,main_camera,&timeline)) return -1;
    w->camera.timeline=timeline;w->camera.timeline_known=1;
    w->camera_selected=r;w->camera_sequence=selected;w->camera_player_scene=player->scene;
    *index=selected;*matched=found;return 0;
}
int messiah_world_camera_sequence_activate(MessiahWorldActors *w,uint64_t actor,
    const uint8_t *name,size_t name_size,size_t *index,uint8_t *matched,
    const MessiahCameraMotion *main_camera,MessiahCameraModeState *mode,
    const MessiahCameraModeControls *controls,uint8_t *sound6,size_t budget) {
    if (!w || !w->camera_valid || !mode || !controls || !sound6) return -1;
    MessiahWorldActor *player=messiah_world_actor_get(w,w->player.player);
    if (!player) return -1;
    MessiahCameraModeState next=*mode;uint8_t sound=0;
    if (next.mode>=0) {
        MessiahCameraModeControls gates=*controls;
        gates.player_present=1;gates.player_category=player->actor.core.type;
        if (w->camera.timeline_known) gates.special=w->camera.timeline.active!=0;
        memcpy(next.euler,w->camera.euler,sizeof next.euler);
        next.desired_angle=w->camera.update.properties.angle;
        if (messiah_camera_mode_previous(&next,&gates,0,&sound)) return -1;
    }
    int rc=messiah_world_camera_sequence_begin(w,actor,name,name_size,index,matched,main_camera,budget);
    if (rc) return rc;
    if (mode->mode==0 && next.mode<0) {
        memcpy(w->camera.euler,next.euler,sizeof next.euler);
        w->camera.update.properties.angle=next.desired_angle;
    }
    *mode=next;*sound6=sound;return 0;
}
static int camera_command_load(MessiahWorldActors *w,uint64_t token,
    const uint8_t *op,size_t size,size_t *budget,size_t memory_limit) {
    if (!w || !token) return -1;
    for (CameraCommand *c=w->camera_commands;c;c=c->next) {
        if (!*budget) return -2;
        --*budget;
        if (c->token==token) return -1;
    }
    MessiahScriptCameraSequence request;
    if (messiah_script_camera_sequence_decode(op,size,&request)) return -1;
    if (request.name_size>SIZE_MAX-sizeof(CameraCommand)) return -2;
    size_t bytes=sizeof(CameraCommand)+request.name_size;
    if (w->camera_command_bytes>memory_limit || bytes>memory_limit-w->camera_command_bytes) return -2;
    CameraCommand *c=calloc(1,sizeof *c);if (!c) return -3;
    if (request.name) {
        c->name=malloc(request.name_size);
        if (!c->name) {free(c);return -3;}
        memcpy(c->name,request.name,request.name_size);
    }
    c->token=token;c->index=request.index;c->name_size=request.name_size;
    c->next=w->camera_commands;w->camera_commands=c;w->camera_command_bytes+=bytes;return 0;
}
int messiah_world_camera_command_load(MessiahWorldActors *w,uint64_t token,
    const uint8_t *op,size_t size,size_t budget,size_t memory_limit) {
    return camera_command_load(w,token,op,size,&budget,memory_limit);
}
int messiah_world_camera_command_token(uint32_t resource,size_t offset,uint64_t *token) {
    if (!resource || offset>UINT32_MAX || !token) return -1;
    *token=((uint64_t)resource<<32)|(uint32_t)offset;return 0;
}
int messiah_world_camera_program_load(MessiahWorldActors *w,uint32_t resource,
    const uint8_t *data,size_t size,const MessiahCmpProgram *program,size_t budget,size_t memory_limit) {
    if (!w || !resource || !data || size>UINT32_MAX || !program ||
        program->operation_count>program->operation_capacity ||
        (program->operation_count && !program->operations)) return -1;
    CameraCommand *original=w->camera_commands;size_t bytes=w->camera_command_bytes;int rc=0;
    for (size_t i=0;i<program->operation_count;++i) {
        if (!budget) {rc=-2;goto fail;}
        --budget;MessiahCmpSpan span=program->operations[i];
        if (span.offset>size || span.length>size-span.offset || span.length<32) {rc=-1;goto fail;}
        if (data[span.offset]!=60) continue;
        uint64_t token;
        if (messiah_world_camera_command_token(resource,span.offset,&token)) {rc=-1;goto fail;}
        rc=camera_command_load(w,token,data+span.offset,span.length,&budget,memory_limit);
        if (rc) goto fail;
    }
    return 0;
fail:
    while (w->camera_commands!=original) {
        CameraCommand *c=w->camera_commands;w->camera_commands=c->next;free(c->name);free(c);
    }
    w->camera_command_bytes=bytes;return rc;
}
int messiah_world_camera_command_run(MessiahWorldActors *w,uint64_t actor,uint64_t token,
    const MessiahCameraMotion *main_camera,MessiahCameraModeState *mode,
    const MessiahCameraModeControls *controls,uint8_t *sound6,size_t budget) {
    if (!w || !token) return -1;
    CameraCommand *c=w->camera_commands;
    for (;c;c=c->next) {if (!budget) return -2;--budget;if (c->token==token) break;}
    if (!c) return -4;
    size_t index=c->index;uint8_t matched;
    int rc=messiah_world_camera_sequence_activate(w,actor,c->name,c->name_size,&index,&matched,
        main_camera,mode,controls,sound6,budget);
    if (rc) return rc;
    if (matched) {
        c->index=index;free(c->name);c->name=NULL;
        w->camera_command_bytes-=c->name_size;c->name_size=0;
    }
    return 0;
}
int messiah_world_camera_command_state(const MessiahWorldActors *w,uint64_t token,
    size_t *index,uint8_t *name_pending,size_t budget) {
    if (!w || !token || !index || !name_pending) return -1;
    for (const CameraCommand *c=w->camera_commands;c;c=c->next) {
        if (!budget) return -2;
        --budget;
        if (c->token==token) {*index=c->index;*name_pending=c->name!=NULL;return 0;}
    }
    return -4;
}
int messiah_world_camera_sequence_binding(const MessiahWorldActors *w,
    uint32_t *record_scene,uint32_t *player_scene,size_t *index) {
    if (!w || !record_scene || !player_scene || !index || !w->camera_selected) return -1;
    *record_scene=w->camera_selected->scene;*player_scene=w->camera_player_scene;*index=w->camera_sequence;return 0;
}
int messiah_world_camera_timeline_control(MessiahWorldActors *w,
    int32_t selector,int32_t mode,uint32_t value) {
    if (!w || !w->camera_valid || !w->camera.timeline_known) return -1;
    return messiah_camera_timeline_control(&w->camera.timeline,selector,mode,value);
}
int messiah_world_camera_pair(MessiahWorldActors *w,uint8_t type,float distance,float angle) {
    if (!w || !w->camera_valid) return -1;
    return messiah_camera_pair(&w->camera.update.properties,&w->camera.script_controls,type,distance,angle);
}
int messiah_world_camera_clearance_set(MessiahWorldActors *w,float value) {
    if (!w || !w->camera_valid) return -1;
    return messiah_camera_ground_clearance(&w->camera.update.properties,value);
}
int messiah_world_camera_source(MessiahWorldActors *w,uint64_t handle,
    const MessiahWorldCameraSourceControls *controls,size_t budget) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !controls || !w->camera_valid) return -1;
    if (controls->mode<0 && controls->fixed_smoothing &&
        (!controls->locked_source ||
         ((controls->locked_source->player_header_flags&0x400000) && !controls->locked_source->ground_ray))) return -4;
    if (controls->mode<0 && controls->fixed_smoothing &&
        !messiah_world_actor_get(w,w->player.player)) return -1;
    uint32_t special=w->camera.timeline_known?w->camera.timeline.active:controls->special_mode;
    if (controls->mode<0 && !controls->fixed_smoothing && special && !w->camera.timeline_known) return -4;
    if (controls->mode>=0 && !controls->fixed_source && !controls->detached_known) return -4;
    MessiahWorldCamera next=w->camera;
    if (controls->mode>=0) {
        if (!next.view_known) return -4;
        MessiahCameraFollow follow;
        const MessiahWorldFixedCamera *fixed=controls->fixed_source;
        float projection_angle;
        if (fixed) {
            if (messiah_camera_fixed_source(fixed->offset,fixed->matrix,&follow)) return -1;
            projection_angle=fixed->angle;
        } else {
            uint64_t link=a->attached_next;size_t visited=0;
            float attached_y=a->position.positions[0][1];
            while (link) {
                if (visited++>=w->count) return -1;
                if (!budget) return -2;
                --budget;
                MessiahWorldActor *attached=messiah_world_actor_get(w,link);
                if (!attached) return -1;
                if (attached->actor.core.type==0x81) {attached_y=attached->position.positions[0][1];break;}
                link=attached->attached_next;
            }
            if (messiah_camera_detached_source(a->position.positions[4],a->position.positions[0][1],
                attached_y,next.euler,next.source_yaw_known?next.source_yaw:controls->detached_yaw,&follow,&next.update.properties.angle)) return -1;
            projection_angle=controls->detached_angle;
        }
        if (messiah_camera_projection(projection_angle,next.width,next.height,&next.projection) ||
            messiah_camera_planes(next.projection.angle_x,next.projection.angle_y,next.view,
                next.update.motion.position,next.planes)) return -1;
        next.projection_known=1;
        memcpy(next.update.reference,follow.reference,sizeof follow.reference);
        memcpy(next.update.desired_position,follow.position,sizeof follow.position);
        memcpy(next.update.desired_target,follow.target,sizeof follow.target);
        messiah_camera_ground_clearance(&next.update.properties,0);
    } else if (controls->fixed_smoothing) {
        MessiahCameraFollow follow;
        if (controls->locked_source->align_player) {
            MessiahWorldActor *player=messiah_world_actor_get(w,w->player.player);
            if (messiah_camera_align_player(player->orientation,next.euler,&next.source_yaw)) return -1;
            next.source_yaw_known=1;
        }
        if (controls->locked_source->player_header_flags&0x400000) {
            MessiahWorldActor *player=messiah_world_actor_get(w,w->player.player);
            MessiahCameraGroundSource ground={.player_height=controls->locked_source->player_height};
            memcpy(ground.camera_position,next.update.motion.position,sizeof ground.camera_position);
            memcpy(ground.player_position,player->position.positions[0],sizeof ground.player_position);
            memcpy(ground.player_reference,player->position.positions[4],sizeof ground.player_reference);
            memcpy(ground.reference,a->position.positions[4],sizeof ground.reference);
            memcpy(ground.orientation,player->orientation,sizeof ground.orientation);
            int rc=messiah_camera_ground_source(&ground,controls->locked_source->ground_ray,
                controls->locked_source->ground_context,&follow,&next.update.properties.angle);
            if (rc) return rc;
        } else if (messiah_camera_locked_source(a->position.positions[0],next.euler,
            next.source_yaw_known?next.source_yaw:controls->locked_source->yaw,&follow,&next.update.properties.angle)) return -1;
        memcpy(next.update.reference,follow.reference,sizeof follow.reference);
        memcpy(next.update.desired_position,follow.position,sizeof follow.position);
        memcpy(next.update.desired_target,follow.target,sizeof follow.target);
        messiah_camera_ground_clearance(&next.update.properties,0);
    } else if (special) {
        MessiahCameraMotion desired;
        memcpy(desired.position,next.update.desired_position,sizeof desired.position);
        memcpy(desired.target,next.update.desired_target,sizeof desired.target);
        if (messiah_camera_timeline_step(&next.timeline,w->camera_selected?
            &w->camera_selected->sequences[w->camera_sequence].tracks:controls->tracks,&next.update.motion,&desired)) return -1;
        memcpy(next.update.desired_position,desired.position,sizeof desired.position);
        memcpy(next.update.desired_target,desired.target,sizeof desired.target);
        special=next.timeline.active;
    } else if (!controls->alternative_bypass && !controls->hold_source) {
        MessiahWorldActor *linked=NULL;
        if (controls->linked_lookup && (a->actor.actor_flags&0x200)) {
            if (!controls->links_known) return -4;
            if (controls->link_count && !controls->links) return -1;
            for (size_t i=0;i<controls->link_count;++i) {
                if (!budget) return -2;
                --budget;
                MessiahWorldActor *candidate=messiah_world_actor_get(w,controls->links[i].actor);
                if (!candidate || (controls->links[i].target &&
                    !messiah_world_actor_get(w,controls->links[i].target))) return -1;
                if (controls->links[i].target==handle) {linked=candidate;break;}
            }
        }
        MessiahCameraFollow follow={0};
        if (linked && linked->actor.core.type==0x48) {
            memcpy(follow.reference,next.update.reference,sizeof follow.reference);
            follow.ground_clearance=next.update.properties.ground_clearance;
            if (messiah_camera_actor_linked(a->position.positions[0],linked->orientation,&follow)) return -1;
        } else if (messiah_camera_actor_follow(a->position.positions[0],a->orientation,
            a->actor.core.body_radius,next.euler,&next.update.properties,&follow)) return -1;
        memcpy(next.update.reference,follow.reference,sizeof follow.reference);
        memcpy(next.update.desired_position,follow.position,sizeof follow.position);
        memcpy(next.update.desired_target,follow.target,sizeof follow.target);
        if (!(linked && linked->actor.core.type==0x48))
            messiah_camera_ground_clearance(&next.update.properties,follow.ground_clearance);
    }
    uint32_t flags=0;
    uint8_t orbit_bypass=controls->fixed_smoothing || special || controls->alternative_bypass;
    if (!orbit_bypass &&
        (next.orbit.angles[0]!=0 || next.orbit.angles[1]!=0 || next.orbit.angles[2]!=0)) {
        MessiahWorldActor *player=messiah_world_actor_get(w,w->player.player);
        if (!player) return -4;
        flags=player->actor.core.flags;
    }
    if (messiah_camera_orbit(a->position.positions[0],flags,controls->orbit_response,
        orbit_bypass,&next.orbit,next.update.desired_position)) return -1;
    int rc=messiah_world_camera_source_finish(w,handle,controls->debug_enabled,
        controls->debug_up,controls->debug_down,&next.update.properties,budget);
    if (rc) return rc;
    w->camera=next;return 0;
}
int messiah_world_camera_source_collision(MessiahWorldActors *w,uint64_t actor,
    const MessiahWorldCameraSourceControls *controls,size_t actor_budget,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace) {
    if (!w || !controls) return -1;
    if (controls->mode>=0 || !controls->fixed_smoothing || !controls->locked_source ||
        !(controls->locked_source->player_header_flags&0x400000))
        return messiah_world_camera_source(w,actor,controls,actor_budget);
    MessiahWorldActor *player=messiah_world_actor_get(w,w->player.player);
    if (!player || !player->scene || (count && !scenes)) return -1;
    if (count>scene_budget) return -2;
    size_t selected=SIZE_MAX;
    for (size_t i=0;i<count;++i) if (scenes[i].owner==player->scene) {selected=i;break;}
    if (selected==SIZE_MAX) return -4;
    MessiahCameraGroundWorld context={.scenes=scenes,.count=count,.selected=selected,
        .scene_budget=scene_budget,.config=config,.scene_workspace=scene_workspace,.object_workspace=object_workspace};
    carry_into(&w->collision,&context.last);
    memcpy(context.last.sweep.start,w->collision.start,sizeof context.last.sweep.start);
    context.last.contacts=w->collision.contacts;
    MessiahWorldCameraSourceControls source=*controls;MessiahWorldLockedCamera locked=*controls->locked_source;
    source.locked_source=&locked;locked.ground_ray=messiah_world_camera_ground_ray;locked.ground_context=&context;
    int rc=messiah_world_camera_source(w,actor,&source,actor_budget);
    if (rc) return rc;
    carry_from(&w->collision,&context.last);return 0;
}
static int camera_advance(MessiahWorldActors *w,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace,const MessiahCameraUpdateControls *controls,
    const float *up,uint32_t *flags,uint8_t *snapped) {
    if (!w || !w->camera_valid || !controls || !flags || !snapped) return -1;
    MessiahCameraUpdateControls selected=*controls;
    selected.motion.interpolate=w->camera.script_controls.interpolate;
    if (w->camera.timeline_known) {
        selected.motion.special_mode=w->camera.timeline.active;
        selected.motion.special_flags=w->camera.timeline.flags;
    }
    MessiahWorldActor *player=messiah_world_actor_get(w,w->player.player);
    if (w->player.player && !player) return -1;
    selected.motion.actor_present=player!=NULL;
    selected.motion.actor_flags=player?player->actor.core.flags:0;
    MessiahCollisionMove last={0};carry_into(&w->collision,&last);
    memcpy(last.sweep.start,w->collision.start,sizeof last.sweep.start);
    last.contacts=w->collision.contacts;
    MessiahCameraUpdate next=w->camera.update;uint32_t bits;uint8_t snap;
    int rc=messiah_world_camera_step(scenes,count,scene_budget,config,scene_workspace,
        object_workspace,&next,&selected,&last,&bits,&snap);
    if (rc) return rc;
    float view[12];
    if (up && messiah_camera_view(next.motion.position,next.motion.target,up,view)) return -1;
    w->camera.update=next;carry_from(&w->collision,&last);
    if (up) {memcpy(w->camera.view,view,sizeof view);w->camera.view_known=1;}
    *flags=bits;*snapped=snap;return 0;
}
int messiah_world_camera_advance(MessiahWorldActors *w,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace,const MessiahCameraUpdateControls *controls,
    uint32_t *flags,uint8_t *snapped) {
    return camera_advance(w,scenes,count,scene_budget,config,scene_workspace,object_workspace,
        controls,NULL,flags,snapped);
}
int messiah_world_camera_advance_view(MessiahWorldActors *w,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace,const MessiahCameraUpdateControls *controls,
    const float up[3],uint32_t *flags,uint8_t *snapped) {
    if (!up) return -1;
    return camera_advance(w,scenes,count,scene_budget,config,scene_workspace,object_workspace,
        controls,up,flags,snapped);
}
int messiah_world_camera_frame(MessiahWorldActors *w,uint64_t actor,
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace,const MessiahWorldCameraFrame *frame,
    uint32_t *flags,uint8_t *snapped) {
    if (!w || !frame || !frame->up || !flags || !snapped || !w->camera_valid) return -1;
    MessiahWorldActor *a=messiah_world_actor_get(w,actor);
    if (!a || !frame->rollback_flags) return -1;
    if (frame->rollback_capacity<w->capacity) return -2;
    MessiahWorldCamera camera=w->camera;MessiahWorldPlayer player=w->player;
    MessiahWorldCollisionCarry carry=w->collision;float position[3];
    memcpy(position,a->position.positions[0],sizeof position);
    for (size_t i=0;i<w->capacity;++i)
        frame->rollback_flags[i]=w->slots[i].state.actor.core.header_flags;
    MessiahCameraUpdateControls update=frame->update;
    update.mode=frame->source.mode;update.motion.fixed_smoothing=frame->source.fixed_smoothing;
    update.motion.special_mode=frame->source.special_mode;
    update.alternative_bypass=frame->source.alternative_bypass;
    update.debug_enabled=frame->source.debug_enabled;
    int rc=messiah_world_camera_source_collision(w,actor,&frame->source,frame->actor_budget,
        scenes,count,scene_budget,config,scene_workspace,object_workspace);
    uint32_t bits;uint8_t snap;
    if (!rc) rc=messiah_world_camera_advance_view(w,scenes,count,scene_budget,config,
        scene_workspace,object_workspace,&update,frame->up,&bits,&snap);
    if (rc) {
        w->camera=camera;w->player=player;w->collision=carry;
        memcpy(a->position.positions[0],position,sizeof position);
        for (size_t i=0;i<w->capacity;++i)
            w->slots[i].state.actor.core.header_flags=frame->rollback_flags[i];
        return rc;
    }
    *flags=bits;*snapped=snap;return 0;
}
int messiah_world_actor_remove(MessiahWorldActors *w,uint64_t handle) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);if (!a) return -1;
    for (size_t i=0;i<w->capacity;++i) if (&w->slots[i].state==a) {
        if (w->player.player==handle) w->player.player=0;
        if (w->player.selected==handle) w->player.selected=0;
        if(w->audio_removed)w->audio_removed(w->audio_context,handle);
        release(a);messiah_model_destroy(w->slots[i].owned_model);
        w->slots[i].owned_model=NULL;w->slots[i].handle=0;--w->count;return 0;
    }
    return -1;
}
size_t messiah_world_actor_count(const MessiahWorldActors *w) {return w?w->count:0;}
int messiah_world_actor_apply_type20_motion(MessiahWorldActors *w,uint64_t handle) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->animation_ready) return -1;
    if (!(a->actor.core.type&0x20)) return -4;
    MessiahActorType20Motion next={0};next.flags=a->actor.core.flags;
    memcpy(next.velocity,a->physical_velocity,sizeof next.velocity);
    memcpy(next.position,a->requested_position,sizeof next.position);
    if (messiah_actor_type20_motion(a->actor.core.type,a->action_record[3],
        a->actor.core.gravity,a->actor.core.terminal_velocity,&next)) return -1;
    memcpy(a->physical_velocity,next.velocity,sizeof next.velocity);
    memcpy(a->requested_position,next.position,sizeof next.position);
    a->actor.core.flags=next.flags;return 0;
}
int messiah_world_actor_apply_ground_motion(MessiahWorldActors *w,uint64_t handle,
    const float offset[3],const MessiahCollisionScene *scenes,size_t count,
    size_t selected,size_t scene_budget,const MessiahSceneMoveConfig *config,
    MessiahCollisionWorkspace *scene_workspace,MessiahCollisionWorkspace *object_workspace) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->animation_ready || !a->actor.core.feet_radius || !config ||
        config->kind!=0 || config->mode!=1 || config->iterations!=1) return -1;
    if ((a->actor.core.type&0x20) || (a->action_record[3]&0x10)) return -4;
    MessiahCollisionGroundSweep sweep;
    if (messiah_collision_ground_sweep(a->position.positions[2],offset,
        a->actor.core.feet_radius,&sweep)) return -1;
    MessiahCollisionMove ground={0},ray={0};
    carry_into(&w->collision,&ground);
    memcpy(ground.sweep.start,sweep.start,sizeof sweep.start);
    memcpy(ground.sweep.end,sweep.end,sizeof sweep.end);
    ground.sweep.radius=sweep.radius;
    int status=messiah_world_move(scenes,count,selected,scene_budget,config,
        scene_workspace,object_workspace,&ground);
    if (status) return status;
    MessiahActorGroundContact contact={ground.sweep.upper,ground.sweep.normal[1],
        {ground.position[0],ground.position[1],ground.position[2]},ground.flags};
    MessiahActorGroundMotion next={0};
    next.flags=a->actor.core.flags&~UINT32_C(0x180000);next.state=a->actor.actor_flags;
    memcpy(next.velocity,a->physical_velocity,sizeof next.velocity);
    memcpy(next.position,a->requested_position,sizeof next.position);
    next.velocity[0]=(float)((long double)next.velocity[0]*0.699999988079071044921875L);
    next.velocity[2]=(float)((long double)next.velocity[2]*0.699999988079071044921875L);
    status=messiah_actor_ground_response(a->action_record[3],a->actor.core.gravity,
        a->actor.core.terminal_velocity,a->actor.core.feet_radius,offset[1],&contact,NULL,&next);
    uint8_t ray_used=0;
    if (status==-4) {
        MessiahSceneMoveConfig ray_config=*config;ray_config.mode=0;
        MessiahWorldCollisionCarry intermediate;
        carry_from(&intermediate,&ground);carry_into(&intermediate,&ray);
        memcpy(ray.sweep.start,sweep.start,sizeof sweep.start);
        memcpy(ray.sweep.end,sweep.start,sizeof sweep.start);
        ray.sweep.end[1]=(float)((long double)sweep.start[1]-1000.0L);
        status=messiah_world_move(scenes,count,selected,scene_budget,&ray_config,
            scene_workspace,object_workspace,&ray);
        if (status) return status;
        MessiahActorGroundRay result={{ray.position[0],ray.position[1],ray.position[2]},ray.flags};
        status=messiah_actor_ground_response(a->action_record[3],a->actor.core.gravity,
            a->actor.core.terminal_velocity,a->actor.core.feet_radius,offset[1],&contact,&result,&next);
        ray_used=1;
    }
    if (status) return status;
    memcpy(a->physical_velocity,next.velocity,sizeof next.velocity);
    memcpy(a->requested_position,next.position,sizeof next.position);
    memcpy(a->ground_plane,next.plane,sizeof next.plane);
    a->actor.core.flags=next.flags;a->actor.actor_flags=next.state;
    a->ground_distance=next.distance;a->ground_movement=ground;
    a->ground_ray=ray;a->ground_ray_used=ray_used;
    a->contact.queries.material_flags=ground.material_flags;
    a->contact.queries.valid|=MESSIAH_COLLISION_MATERIAL;
    carry_from(&w->collision,ray_used?&ray:&ground);return 0;
}
int messiah_world_actor_collide_sphere(MessiahWorldActors *w,uint64_t handle,
    const float offset[3],
    const MessiahCollisionScene *scenes,size_t count,size_t scene_budget,
    const MessiahSceneMoveConfig *config,MessiahCollisionWorkspace *scene_workspace,
    MessiahCollisionWorkspace *object_workspace) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->position.valid || !a->actor.core.feet_radius || !config ||
        config->kind!=0 || config->mode!=1 || config->iterations!=5) return -1;
    MessiahPoseCollisionFrame frame;
    if (messiah_pose_collision_prepare(a->position.positions[2],a->requested_position,
        offset,a->previous_orientation,a->orientation,&frame)) return -1;
    MessiahCollisionMove next={0};
    carry_into(&w->collision,&next);
    memcpy(next.sweep.start,frame.start,sizeof frame.start);
    memcpy(next.sweep.end,frame.end,sizeof frame.end);
    next.sweep.radius=a->actor.core.feet_radius;next.flags=a->actor.core.flags;
    int status=messiah_world_move(scenes,count,SIZE_MAX,scene_budget,config,
        scene_workspace,object_workspace,&next);
    if (status) return status;
    if (messiah_pose_collision_finish(&frame,next.position,&frame)) return -1;
    memcpy(a->position.positions[0],frame.end,sizeof frame.end);
    memcpy(a->position.positions[2],frame.start,sizeof frame.start);
    a->actor.core.flags=next.flags;a->movement=next;
    carry_from(&w->collision,&next);return 0;
}
int messiah_world_actor_finish_motion(MessiahWorldActors *w,uint64_t handle) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a) return -1;
    memset(a->animation_velocity,0,sizeof a->animation_velocity);
    a->actor.core.header_flags&=(uint16_t)~4u;
    a->previous_core_flags=a->actor.core.flags;
    memcpy(a->position.positions[3],a->position.positions[2],sizeof a->position.positions[3]);
    memcpy(a->position.positions[2],a->position.positions[0],sizeof a->position.positions[2]);
    memcpy(a->previous_orientation,a->orientation,sizeof a->previous_orientation);
    return 0;
}
int messiah_world_actor_publish_contact(MessiahWorldActors *w,uint64_t handle) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a) return -1;
    MessiahActorContactState next=a->contact;
    if (messiah_collision_publish_actor(a->actor.core.flags,a->orientation,
        a->position.positions[2],w->collision.normal,w->collision.start,&next)) return -1;
    a->contact=next;a->contact_flags=a->actor.core.flags;
    a->contact_fraction=w->collision.fraction;a->contact_count=(uint8_t)w->collision.contacts;
    if (a->actor.core.flags&0x4000000) a->actor.actor_flags|=0x20;
    return 0;
}
int messiah_world_actor_collision_query(MessiahWorldActors *w,uint64_t handle,
    int16_t query,int32_t mask,int32_t *value) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (a && query==25 && value) {
        *value=messiah_contact_distance_percent(a->contact_fraction);return 0;
    }
    if (a && query==23) {
        if (!value) return -1;
        *value=a->ground_distance;return 0;
    }
    return a?messiah_collision_query(&a->contact.queries,query,mask,value):-1;
}
int messiah_world_actor_spawn(MessiahWorldActors *w,const uint8_t *cmp,
    size_t size,int32_t id,const MessiahModel *model,unsigned quality,
    uint32_t scene,uint32_t serial,const float spawn[3],size_t limit,uint64_t *handle) {
    if (!w || !handle || !model || !scene || !spawn || quality>2) return -1;
    if (w->count==w->capacity || w->next==UINT64_MAX) return -2;
    MessiahActorModelSpec spec;MessiahWorldActor a={0};
    if (messiah_actor_model_spec(cmp,size,id,&spec)) return -1;
    int rc=messiah_actor_instance_init(cmp,size,id,&a.actor);
    if (rc && rc!=-2) return rc;
    size_t locals=a.actor.variables.size;
    if (locals>limit) return -2;
    if (locals) {
        a.actor.variables.data=malloc(locals);if (!a.actor.variables.data) return -3;
        a.actor.variables.capacity=locals;
        rc=messiah_actor_instance_init(cmp,size,id,&a.actor);
        if (rc) goto fail;
    }
    const uint8_t *header=cmp+spec.definition.header_offset;
    rc=messiah_actor_position_init(&a.position,header,542,spawn);if (rc) goto fail;
    if (a.actor.has_ai) {rc=messiah_ai_init(header,542,serial,&a.ai);if (rc) goto fail;}
    rc=messiah_model_instance_create_for_actor(model,&spec,&a.actor,quality,limit-locals,&a.model_instance);
    if (rc) goto fail;
    unsigned health=header[28]|(unsigned)header[29]<<8;
    a.header_health=(int16_t)(health<32768?(int)health:(int)health-65536);
    a.ai_category=header[13];a.ai_sight_bone=header[0x118];
    a.ai_object_range=(uint16_t)(header[0x100]|(uint16_t)header[0x101]<<8);
    a.header_radius=(uint16_t)(header[32]|(uint16_t)header[33]<<8);
    unsigned offset=header[34]|(unsigned)header[35]<<8;
    a.header_offset=(int16_t)(offset<32768?(int)offset:(int)offset-65536);
    a.scene=scene;a.serial=serial;
    a.orientation[0]=a.orientation[4]=a.orientation[8]=1;
    for (size_t i=0;i<w->capacity;++i) if (!w->slots[i].handle) {
        w->slots[i].state=a;w->slots[i].handle=w->next++;
        ++w->count;*handle=w->slots[i].handle;return 0;
    }
    rc=-2;
fail:
    release(&a);return rc;
}

int messiah_world_actor_spawn_parented(MessiahWorldActors *w,const uint8_t *cmp,
    size_t size,int32_t id,const MessiahModel *model,unsigned quality,
    uint32_t scene,uint32_t serial,const float spawn[3],uint64_t parent,
    const float matrix[12],const float angles[3],size_t limit,uint64_t *handle) {
    if (!w || !handle) return -1;
    MessiahActorModelSpec spec;
    if (messiah_actor_model_spec(cmp,size,id,&spec)) return -1;
    const uint8_t *header=cmp+spec.definition.header_offset;
    MessiahWorldActor *p=parent?messiah_world_actor_get(w,parent):NULL;
    if (parent && !p) return -1;
    MessiahWorldActor *source=p && p->animation_source?
        messiah_world_actor_get(w,p->animation_source):NULL;
    /* Never turn a dangling owned handle into an absent original pointer. */
    if (p && p->animation_source && !source) return -1;
    int reset=(header[0x104]&0x10) && source && (source->actor.core.type&0x20);
    float orientation[12]={1,0,0,0,1,0,0,0,1,0,0,0},delta[3]={0};
    if (!reset) {
        const float *input=matrix?matrix:(p?p->orientation:NULL);
        if (input) memcpy(orientation,input,sizeof orientation);
    }
    if (angles) memcpy(delta,angles,sizeof delta);
    for (unsigned i=0;i<12;++i) if (!isfinite(orientation[i])) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(delta[i])) return -1;
    uint64_t link=reset?0:((header[8]&8) && p?p->animation_source:parent);
    uint64_t created;
    int rc=messiah_world_actor_spawn(w,cmp,size,id,model,quality,scene,serial,spawn,limit,&created);
    if (rc) return rc;
    MessiahWorldActor *a=messiah_world_actor_get(w,created);
    memcpy(a->orientation,orientation,sizeof orientation);
    memcpy(a->rotation_alternate,orientation,sizeof orientation);
    memcpy(a->rotation_delta,delta,sizeof delta);
    a->animation_source=link;
    *handle=created;return 0;
}

int messiah_world_actor_load(MessiahWorldActors *w,const uint8_t *cmp,size_t size,
    int32_t id,unsigned quality,uint32_t scene,uint32_t serial,
    const float spawn[3],uint64_t parent,const float matrix[12],const float angles[3],
    unsigned depth,unsigned options,size_t model_limit,size_t actor_limit,
    MessiahModelRead read,MessiahModelRelease release_blob,void *context,uint64_t *handle) {
    if (!w || !handle || !spawn || !scene || quality>2 ||
        (parent && !messiah_world_actor_get(w,parent))) return -1;
    if (w->count==w->capacity || w->next==UINT64_MAX) return -2;
    MessiahModel *model=NULL;
    int rc=messiah_actor_model_load(cmp,size,id,depth,options,model_limit,read,release_blob,context,&model);
    if (rc) return rc;
    uint64_t created;
    rc=messiah_world_actor_spawn_parented(w,cmp,size,id,model,quality,scene,serial,
        spawn,parent,matrix,angles,actor_limit,&created);
    if (rc) {messiah_model_destroy(model);return rc;}
    /* No fallible work remains after publication. Keep ownership in the slot,
     * outside copied public actor snapshots used by transactional updates. */
    for (size_t i=0;i<w->capacity;++i) if (w->slots[i].handle==created) {
        w->slots[i].owned_model=model;break;
    }
    *handle=created;return 0;
}

int messiah_world_actor_prepare_animation(MessiahWorldActors *w,uint64_t handle,
    const uint8_t *cmp,size_t size,const MessiahCmpAction *action,
    const MessiahAnimationArchive *archive,MessiahAnimationRandom *random,
    uint32_t combined_class,size_t limit) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || a->animation_ready || !random || !cmp || !action || !archive ||
        action->id!=a->actor.current_action || action->record_offset>size ||
        size-action->record_offset<52) return -1;
    const uint8_t *record=cmp+action->record_offset;
    if ((record[0]|(uint16_t)record[1]<<8)!=action->id) return -1;
    MessiahActionAnimations resources={0};
    int rc=messiah_action_animations_build(cmp,size,action,archive,&resources);
    if (rc && rc!=-2) return -1;
    if (resources.part_count>limit/sizeof(*resources.parts)) return -2;
    size_t bytes=resources.part_count*sizeof(*resources.parts);
    if (resources.group_count>(limit-bytes)/sizeof(*resources.groups)) return -2;
    if (resources.part_count) resources.parts=calloc(resources.part_count,sizeof(*resources.parts));
    if (resources.group_count) resources.groups=calloc(resources.group_count,sizeof(*resources.groups));
    if ((resources.part_count && !resources.parts) ||
        (resources.group_count && !resources.groups)) {rc=-3;goto done;}
    resources.part_capacity=resources.part_count;resources.group_capacity=resources.group_count;
    rc=messiah_action_animations_build(cmp,size,action,archive,&resources);if (rc) goto done;
    MessiahAnimationRandom next=*random;size_t selected;uint8_t ordinal=0;
    rc=messiah_action_animation_select(resources.groups,resources.group_count,&next,
        combined_class,a->actor.core.flags,&selected,&ordinal);
    if (rc || (resources.group_count && selected==SIZE_MAX)) {rc=-1;goto done;}
    const MessiahModelInstanceView *instance=messiah_model_instance_get(a->model_instance);
    const MessiahModelView *model=messiah_model_get(instance->model);
    float scale=1;
    if (resources.group_count) {
        const MessiahAnimationSequence *sequence=&resources.groups[selected].sequence;
        float height;memcpy(&height,model->geometry+8,sizeof height);
        if (sequence->sample_count!=model->node_count ||
            messiah_pose_animation_scale(height,sequence,&scale)) {rc=-1;goto done;}
    }
    size_t resource_bytes=bytes+resources.group_count*sizeof(*resources.groups);
    if (sizeof(MessiahWorldActionResource)>limit-resource_bytes) {rc=-2;goto done;}
    MessiahWorldActionResource *cached=calloc(1,sizeof *cached);
    if (!cached) {rc=-3;goto done;}
    cached->resources=resources;memcpy(cached->record,record,52);
    a->action_resources=cached;a->action_resource_bytes=resource_bytes+sizeof *cached;
    a->animations=resources;memcpy(a->action_record,record,52);
    a->selected_group=selected;a->animation_ordinal=ordinal;a->animation_scale=scale;
    a->playback=(MessiahAnimationPlayback){0};
    a->playback.action=a->action_record;a->playback.group=resources.group_count?a->animations.groups+selected:NULL;
    a->playback.current_action=a->actor.current_action;
    a->playback.body_radius=a->actor.core.body_radius;a->playback.body_offset=a->actor.core.body_offset;
    a->pose=(MessiahPoseState){0};a->pose.flags=1;a->playback.model_flags=1;
    a->animation_ready=1;*random=next;return 0;
done:
    free(resources.parts);free(resources.groups);return rc;
}

const MessiahWorldAI *messiah_world_ai(const MessiahWorldActors *w) {return w?&w->ai:NULL;}
int messiah_world_ai_prepare(MessiahWorldActors *w,size_t capacity,uint32_t seed,size_t limit) {
    if (!w || w->ai.ready) return -1;
    if (capacity>limit/sizeof(MessiahAIWork)) return -2;
    MessiahAIWork *entries=capacity?calloc(capacity,sizeof *entries):NULL;
    if (capacity && !entries) return -3;
    w->ai=(MessiahWorldAI){{entries,0,capacity},seed,1};return 0;
}
int messiah_world_actor_reserve_ai_timers(MessiahWorldActors *w,uint64_t handle,size_t capacity,size_t limit) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    /* Timed CreateActor is also used by effects without an AI record. */
    if (!a) return -1;
    if (capacity<a->ai_timers.capacity) return -1;
    if (capacity>limit/sizeof(MessiahAITimer)) return -2;
    if (capacity==a->ai_timers.capacity) return 0;
    MessiahAITimer *entries=calloc(capacity,sizeof *entries);if (!entries) return -3;
    if (a->ai_timers.count) memcpy(entries,a->ai_timers.entries,a->ai_timers.count*sizeof *entries);
    free(a->ai_timers.entries);a->ai_timers.entries=entries;a->ai_timers.capacity=capacity;return 0;
}
typedef struct { MessiahWorldAISearchRun run;void *context; } SearchRun;
static int run_search(void *context,const MessiahAIWork *work) {
    SearchRun *c=context;
    return c->run && work->kind==201?c->run(c->context,(uint64_t)work->actor,work->argument):-1;
}
int messiah_world_actor_check_target(MessiahWorldActors *w,uint64_t handle,
    const MessiahScriptTargetCheck *request,MessiahWorldAISearchRun run,void *context,
    MessiahAITargetSchedule *out) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->ai.valid || !w->ai.ready || !request || handle>SIZE_MAX) return -1;
    SearchRun service={run,context};
    return messiah_ai_target_schedule_dispatch(&a->ai_timers,&w->ai.queue,&w->ai.random_state,
        (size_t)handle,201,request->key,a->actor.active_time,request->interval,request->force,
        run_search,&service,out);
}
int messiah_world_ai_work_step(MessiahWorldActors *w,const uint64_t *live,size_t count,
    size_t budget,MessiahWorldAISearchRun run,void *context) {
    if (!w || !w->ai.ready || (count && !live)) return -1;
    if (!w->ai.queue.count) return 1;
    MessiahAIWork oldest=w->ai.queue.entries[w->ai.queue.count-1];
    MessiahWorldActor *a=messiah_world_actor_get(w,(uint64_t)oldest.actor);
    if (a && a->ai.valid) for (size_t i=0;i<count;++i) {
        if (!budget) return -2;
        --budget;
        if (live[i]==(uint64_t)oldest.actor) {
            if (oldest.kind!=201 || !run || run(context,(uint64_t)oldest.actor,oldest.argument)) return -1;
            break;
        }
    }
    --w->ai.queue.count;return 0;
}

typedef struct {
    MessiahWorldActor **actors;MessiahAISearchActor *snapshot;
    const MessiahWorldAISight *sight;MessiahWorldCollisionCarry carry;
} WorldSearch;
static int search_angle(void *context,size_t observer,size_t candidate,uint8_t bone,int32_t *angle) {
    (void)bone;WorldSearch *c=context;
    return messiah_ai_sight_angle(c->snapshot[observer].position,c->snapshot[candidate].position,
        c->actors[observer]->orientation,angle);
}
static int search_ray(void *context,size_t scene,int32_t kind,const float start[3],const float end[3],int *blocked) {
    WorldSearch *c=context;const MessiahWorldAISight *s=c->sight;size_t selected=SIZE_MAX;
    if (scene!=SIZE_MAX) {
        if (s->scene_count>s->scene_budget) return -2;
        for (size_t i=0;i<s->scene_count;++i) if (s->scenes[i].owner==scene) {selected=i;break;}
        if (selected==SIZE_MAX) return -1;
    }
    MessiahSceneMoveConfig config=s->config;config.kind=kind;config.mode=0;config.iterations=1;
    MessiahCollisionMove move={0};carry_into(&c->carry,&move);
    memcpy(move.sweep.start,start,sizeof move.sweep.start);memcpy(move.sweep.end,end,sizeof move.sweep.end);
    int rc=messiah_world_move(s->scenes,s->scene_count,selected,s->scene_budget,&config,
        s->scene_workspace,s->object_workspace,&move);
    if (rc) return rc;
    carry_from(&c->carry,&move);*blocked=move.flags!=0;return 0;
}
static int search_visibility(void *context,size_t observer,size_t candidate,int *blocked) {
    WorldSearch *c=context;MessiahAISearchServices service={.context=c,.object_blocked=search_ray};
    return messiah_ai_visibility(c->snapshot+observer,c->snapshot+candidate,&service,blocked);
}
static void ai_word(uint8_t *p,uint32_t value) {
    for (unsigned i=0;i<4;++i) p[i]=(uint8_t)(value>>(8*i));
}
int messiah_world_actor_search(MessiahWorldActors *w,uint64_t handle,
    const uint64_t *handles,size_t count,const size_t *ai_order,size_t ai_count,
    const size_t *object_order,size_t object_count,size_t parent,size_t target,
    int32_t interval,const MessiahWorldAISight *sight,size_t budget,size_t limit) {
    if (!w || !handle || !handles || !count || !sight ||
        (sight->scene_count && !sight->scenes) || !sight->scene_workspace || !sight->object_workspace) return -1;
    size_t stride=sizeof(MessiahWorldActor *)+sizeof(MessiahAISearchActor)+2;
    if (count>limit/stride || count>budget) return -2;
    MessiahWorldActor **actors=calloc(count,sizeof *actors);
    MessiahAISearchActor *snapshot=calloc(count,sizeof *snapshot);
    uint8_t *scratch=calloc(count,1),*seen=calloc(count,1);int rc=-3;
    if (!actors || !snapshot || !scratch || !seen) goto done;
    size_t observer=SIZE_MAX,remaining=budget;rc=-1;
    for (size_t i=0;i<count;++i) {
        if (!remaining--) {rc=-2;goto done;}
        for (size_t j=0;j<i;++j) {
            if (!remaining--) {rc=-2;goto done;}
            if (handles[i]==handles[j]) goto done;
        }
        MessiahWorldActor *a=messiah_world_actor_get(w,handles[i]);if (!a) goto done;
        if (a->actor.has_ai && !a->ai.valid) goto done;
        actors[i]=a;if (handles[i]==handle) observer=i;
        MessiahAISearchActor *v=snapshot+i;v->ai=a->ai.valid?&a->ai:NULL;
        memcpy(v->position,a->position.positions[0],sizeof v->position);
        v->flags=a->actor.actor_flags;v->state=a->actor.state;v->scene=a->scene;
        v->body_radius=a->actor.core.body_radius;v->object_range=a->ai_object_range;
        v->category=a->ai_category;v->sight_bone=a->ai_sight_bone;
        v->has_action=a->animation_ready;v->action_noise=a->animation_ready?a->action_record[5]:0;
        if (a->poses) {
            if (a->ai_sight_bone>=a->pose_count) goto done;
            v->has_sight_point=1;memcpy(v->sight_point,a->poses+12*a->ai_sight_bone+9,sizeof v->sight_point);
        }
    }
    if (observer==SIZE_MAX || !actors[observer]->ai.valid) goto done;
    WorldSearch context={actors,snapshot,sight,w->collision};
    MessiahAISearchServices services={&context,search_angle,search_visibility,search_ray};
    MessiahAISearchResult result;
    rc=messiah_ai_search(snapshot,count,ai_order,ai_count,object_order,object_count,
        observer,parent,target,interval,budget,&services,scratch,seen,&result);
    if (rc) goto done;
    MessiahWorldActor *a=actors[observer];
    memset(a->ai_contacts,0,sizeof a->ai_contacts);a->ai_contact_count=result.count;
    for (size_t i=0;i<result.count;++i) {
        a->ai_contacts[i]=(MessiahWorldAIContact){handles[result.contacts[i].actor],result.contacts[i].kind};
        /* Original pointer slots stay zero; native contacts use owned handles. */
        ai_word(a->ai.record+0xbc+8*i,0);a->ai.record[0xc0+8*i]=result.contacts[i].kind;
    }
    ai_word(a->ai.record+0xb8,(uint32_t)result.count);ai_word(a->ai.record+0x18,result.elapsed);
    a->ai.record[0xb2]=result.flags;a->ai.record[0xb3]=result.previous_flags;
    for (size_t i=0;i<count;++i) if (actors[i]->ai.valid) actors[i]->ai.record[0x18f]=seen[i];
    w->collision=context.carry;
done:
    free(actors);free(snapshot);free(scratch);free(seen);return rc;
}

const MessiahWorldNearby *messiah_world_nearby(const MessiahWorldActors *w) {return w?&w->nearby:NULL;}
int messiah_world_actor_set_nearby_offset(MessiahWorldActors *w,uint64_t handle,const float offset[3]) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !offset) return -1;
    for (unsigned i=0;i<3;++i) if (!isfinite(offset[i])) return -1;
    memcpy(a->nearby_offset,offset,sizeof a->nearby_offset);a->nearby_offset_valid=1;return 0;
}
int messiah_world_actor_nearby(MessiahWorldActors *w,uint64_t handle,
    const uint64_t *ordered,size_t count,const MessiahScriptNearby *request,size_t budget,size_t limit) {
    MessiahWorldActor *observer=messiah_world_actor_get(w,handle);
    if (!observer || !request || (request->enabled && count && !ordered)) return -1;
    if (!request->enabled) {
        w->nearby=(MessiahWorldNearby){0};if (request->set_target) observer->nearby_selected=0;return 0;
    }
    if (count>budget || count>limit/sizeof(MessiahNearbyActor)) return -2;
    MessiahNearbyActor *actors=count?calloc(count,sizeof *actors):NULL;
    if (count && !actors) return -3;
    size_t remaining=budget;int rc=-1;
    for (size_t i=0;i<count;++i) {
        if (!remaining--) {rc=-2;goto done;}
        for (size_t j=0;j<i;++j) {
            if (!remaining--) {rc=-2;goto done;}
            if (ordered[i]==ordered[j]) goto done;
        }
        MessiahWorldActor *a=messiah_world_actor_get(w,ordered[i]);
        if (!a || !a->ai.valid || ((a->actor.state&0x100) && !a->nearby_offset_valid)) goto done;
        memcpy(actors[i].position,a->position.positions[0],sizeof actors[i].position);
        memcpy(actors[i].offset,a->nearby_offset,sizeof actors[i].offset);
        actors[i].actor_flags=a->actor.state;actors[i].header_class=a->actor.header_class;
        actors[i].type=a->actor.core.type;actors[i].rank=a->actor.rank;
    }
    MessiahNearbyState result={w->nearby.header_class,w->nearby.type,w->nearby.rank,SIZE_MAX};
    rc=messiah_actor_nearby(actors,count,observer->position.positions[0],request->enabled,
        request->radius,request->set_target,budget,&result);
    if (rc) goto done;
    w->nearby=(MessiahWorldNearby){result.header_class,result.type,result.rank};
    if (request->set_target) observer->nearby_selected=result.selected==SIZE_MAX?0:ordered[result.selected];
done:
    free(actors);return rc;
}

int messiah_world_actor_update_ai(MessiahWorldActors *w,uint64_t handle,
    const MessiahWorldAILink *links,size_t count,size_t target,size_t group_target,
    size_t budget,size_t limit) {
    if (!w || !handle || !links || !count || (target!=SIZE_MAX && target>=count) ||
        (group_target!=SIZE_MAX && group_target>=count)) return -1;
    const size_t stride=2*sizeof(MessiahAIWorldActor)+sizeof(MessiahWorldActor *)+3*sizeof(float);
    if (count>limit/stride || count>budget) return -2;
    MessiahAIWorldActor *view=calloc(count,sizeof *view),*scratch=calloc(count,sizeof *scratch);
    MessiahWorldActor **actors=calloc(count,sizeof *actors);
    float (*positions)[3]=calloc(count,sizeof *positions);
    int rc=-3;size_t leader=SIZE_MAX,remaining=budget;
    if (!view || !scratch || !actors || !positions) goto done;
    rc=-1;
    for (size_t i=0;i<count;++i) {
        if (!remaining--) {rc=-2;goto done;}
        if (!links[i].handle || (links[i].attached_next!=SIZE_MAX && links[i].attached_next>=count) ||
            (links[i].group_next!=SIZE_MAX && links[i].group_next>=count)) goto done;
        for (size_t j=0;j<i;++j) {
            if (!remaining--) {rc=-2;goto done;}
            if (links[j].handle==links[i].handle) goto done;
        }
        MessiahWorldActor *a=messiah_world_actor_get(w,links[i].handle);
        if (!a || !a->ai.valid) goto done;
        actors[i]=a;memcpy(positions[i],a->position.positions[0],sizeof positions[i]);
        view[i]=(MessiahAIWorldActor){a->ai.valid?&a->ai:NULL,a->actor.core.flags,
            a->actor.core.type,links[i].attached_next,links[i].group_next};
        if (links[i].handle==handle) leader=i;
    }
    if (leader==SIZE_MAX || !actors[leader]->ai.valid) goto done;
    MessiahAIUpdate next;
    rc=messiah_ai_update(view,count,leader,actors[leader]->actor.core.health,
        actors[leader]->header_health,target,group_target,(const float (*)[3])positions,
        scratch,count,budget,&next);
    if (rc) goto done;
    /* Self reset is already part of the computed state before increment. */
    if (next.reset_target!=SIZE_MAX && next.reset_target!=leader)
        memset(actors[next.reset_target]->ai.record+0x14,0,4);
    actors[leader]->ai=next.state;
done:
    free(view);free(scratch);free(actors);free(positions);return rc;
}

int messiah_world_actor_spawn_action(MessiahWorldActors *w,uint64_t handle,
    const uint8_t *cmp,size_t size,uint32_t requested,const MessiahCmpAction *action,
    const MessiahAnimationArchive *archive,MessiahAnimationRandom *random,
    uint32_t combined_class,size_t limit) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->animation_ready || !random) return -1;
    if (!requested || requested==a->actor.current_action ||
        ((a->actor.state&0x400000) && a->actor.core.health>0))
        return messiah_actor_spawn_action(&a->actor,&a->playback,random,requested,NULL,NULL,
            combined_class,a->header_radius,a->header_offset,&a->previous_action,&a->animation_ordinal);
    if (!cmp || !action || !archive || requested!=action->id || action->record_offset>size ||
        size-action->record_offset<52) return -1;
    const uint8_t *record=cmp+action->record_offset;
    if (requested!=(uint32_t)(record[0]|(uint32_t)record[1]<<8)) return -1;
    MessiahActorInstance gate_actor=a->actor;uint16_t gate_previous=a->previous_action;
    uint8_t gate_ordinal=a->animation_ordinal;
    if (!messiah_actor_spawn_action(&gate_actor,NULL,NULL,requested,record,NULL,combined_class,
        a->header_radius,a->header_offset,&gate_previous,&gate_ordinal)) {
        a->previous_action=gate_previous;return 0;
    }
    MessiahWorldActionResource *cached=a->action_resources,*created=NULL;
    while (cached && memcmp(cached->record,record,52)) cached=cached->next;
    int rc=-1;size_t bytes=0;
    if (!cached) {
        if (a->action_resource_bytes>limit || sizeof *created>limit-a->action_resource_bytes) return -2;
        created=calloc(1,sizeof *created);if (!created) return -3;
        cached=created;MessiahActionAnimations *r=&cached->resources;
        rc=messiah_action_animations_build(cmp,size,action,archive,r);
        if (rc && rc!=-2) goto fail;
        size_t available=limit-a->action_resource_bytes-sizeof *created;
        if (r->part_count>available/sizeof *r->parts) {rc=-2;goto fail;}
        bytes=r->part_count*sizeof *r->parts;
        if (r->group_count>(available-bytes)/sizeof *r->groups) {rc=-2;goto fail;}
        bytes+=r->group_count*sizeof *r->groups+sizeof *created;
        r->parts=calloc(r->part_count?r->part_count:1,sizeof *r->parts);
        r->groups=calloc(r->group_count?r->group_count:1,sizeof *r->groups);
        if (!r->parts || !r->groups) {rc=-3;goto fail;}
        r->part_capacity=r->part_count;r->group_capacity=r->group_count;
        rc=messiah_action_animations_build(cmp,size,action,archive,r);if (rc) goto fail;
        memcpy(cached->record,record,52);
    }
    MessiahWorldActor next=*a;MessiahAnimationRandom rng=*random;
    next.playback.model_flags=next.pose.flags;
    memcpy(next.playback.rotation,next.action_rotation,sizeof next.action_rotation);
    rc=messiah_actor_spawn_action(&next.actor,&next.playback,&rng,requested,cached->record,
        &cached->resources,combined_class,next.header_radius,next.header_offset,
        &next.previous_action,&next.animation_ordinal);
    if (rc) goto fail;
    if (next.actor.current_action==a->actor.current_action) {
        a->previous_action=next.previous_action;rc=0;goto fail;
    }
    const MessiahModelView *model=messiah_model_get(messiah_model_instance_get(a->model_instance)->model);
    float height,scale;memcpy(&height,model->geometry+8,4);
    if (!next.playback.group || next.playback.group->sequence.sample_count!=model->node_count ||
        messiah_pose_animation_scale(height,&next.playback.group->sequence,&scale)) {rc=-1;goto fail;}
    next.pose.flags=next.playback.model_flags;
    next.animations=cached->resources;
    next.selected_group=(size_t)(next.playback.group-cached->resources.groups);
    next.animation_scale=scale;memcpy(next.action_record,cached->record,52);
    memcpy(next.action_rotation,next.playback.rotation,sizeof next.action_rotation);
    if (created) {created->next=next.action_resources;next.action_resources=created;next.action_resource_bytes+=bytes;}
    *a=next;a->playback.action=a->action_record;*random=rng;return 0;
fail:
    if (created) {free(created->resources.parts);free(created->resources.groups);free(created);}
    return rc;
}

/* On success replaces only the scratch actor's pose pointer. Caller owns both
 * the old allocation and the new one until its full transaction commits. */
static int world_evaluate_pose(MessiahWorldActor *next,const float matrix[12],size_t limit,
    int advance_binding) {
    MessiahAnimationPlayback binding=next->playback;
    if (messiah_animation_pose_bind(&binding,&next->pose_binding)) return -1;
    if (advance_binding) next->playback=binding;
    const MessiahModelInstanceView *instance=messiah_model_instance_get(next->model_instance);
    /* Linked node overrides are not yet composed by the skeletal evaluator. */
    if (!instance || instance->rotations.count) return -4;
    const MessiahModelView *model=messiah_model_get(instance->model);
    if (!model->node_count || model->node_count>SIZE_MAX/(24*sizeof(float))) return -1;
    size_t bytes=model->node_count*12*sizeof(float);
    if (bytes>limit/2) return -2;
    float height,first_scale,second_scale=1;
    memcpy(&height,model->geometry+8,sizeof height);
    const MessiahActionAnimationGroup *first=next->pose_binding.first,*second=next->pose_binding.second;
    if (!first || messiah_pose_animation_scale(height,&first->sequence,&first_scale) ||
        (second && messiah_pose_animation_scale(height,&second->sequence,&second_scale))) return -1;
    next->pose.packed_frame=next->pose_binding.packed_frame;
    next->pose.second_frame=next->pose_binding.second_frame;next->pose.blend=next->pose_binding.blend;
    memcpy(next->pose.world,matrix,sizeof next->pose.world);
    float *poses=malloc(bytes);if (!poses) return -3;
    if (messiah_pose_evaluate(model->geometry+model->node_offset,model->geometry_size-model->node_offset,
        model->node_count,&first->sequence,first->flags,first_scale,
        second?&second->sequence:NULL,second?second->flags:0,second_scale,NULL,
        limit-bytes,&next->pose,poses,model->node_count*12,NULL,0)) {free(poses);return -1;}
    next->poses=poses;next->pose_count=model->node_count;
    next->playback.model_flags=next->pose.flags;
    ++next->pose_updates;
    return 0;
}
int messiah_world_actor_evaluate_bound_pose(MessiahWorldActors *w,uint64_t handle,size_t limit) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->animation_ready || !a->playback.group || !a->playback.action ||
        !a->model_orientation_source) return -1;
    MessiahWorldActor *source=messiah_world_actor_get(w,a->model_orientation_source);
    if (!source) return -1;
    MessiahWorldActor next=*a;
    memcpy(next.effective_orientation,source->orientation,sizeof next.effective_orientation);
    int rc=world_evaluate_pose(&next,source->orientation,limit,0);
    if (rc) return rc;
    /*4699e0 temporarily adds/subtracts actor height through model+4c. The
     * float round trip can change source Y, so publish it only on success. */
    float restored_y=next.pose.world[10];
    free(a->poses);*a=next;source->orientation[10]=restored_y;
    return 0;
}
int messiah_world_actor_update_pose(MessiahWorldActors *w,uint64_t handle,size_t limit) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->animation_ready || !a->playback.group || !a->playback.action) return -1;
    if (a->model_orientation_source) return -4;
    /* Pending60 rotation needs original orientation/camera stage before pose. */
    for (unsigned i=0;i<3;++i) if (a->rotation_delta[i]!=0) return -4;
    MessiahWorldActor next=*a;
    MessiahAnimationClock clock={next.playback.phase,next.actor.actor_flags,next.actor.core.flags,next.actor.core.header_flags};
    MessiahAnimationClockEffect effect;
    if (messiah_animation_clock_step(&clock,next.playback.group,next.playback.action,&effect)) return -1;
    if (effect.release_constraint) return -4;
    if (messiah_pose_end_rotation(effect.rotation_degrees,next.orientation,next.action_rotation)) return -1;
    uint16_t action_rotation=(uint16_t)(next.playback.action[6]|(uint16_t)next.playback.action[7]<<8);
    if (messiah_pose_action_transform(action_rotation,next.orientation,next.action_rotation,next.effective_orientation)) return -1;
    next.playback.phase=clock.phase;
    float matrix[12];memcpy(matrix,next.effective_orientation,sizeof matrix);
    memcpy(matrix+9,next.position.positions[0],3*sizeof(float));
    int rc=world_evaluate_pose(&next,matrix,limit,1);if (rc) return rc;
    const MessiahActionAnimationGroup *first=next.pose_binding.first;
    MessiahRootMotion movement;
    memcpy(movement.delta,next.pose.delta,sizeof movement.delta);
    memcpy(movement.position,next.position.positions[0],sizeof movement.position);
    int16_t motion[3];
    for (unsigned j=0;j<3;++j) {
        unsigned v=next.playback.action[14+j*2]|(unsigned)next.playback.action[15+j*2]<<8;
        motion[j]=(int16_t)(v<32768?(int32_t)v:(int32_t)v-65536);
    }
    if (messiah_pose_root_motion(first->flags,next.runtime_flags186,motion,
        next.animation_velocity,next.effective_orientation,&movement)) {free(next.poses);return -1;}
    memcpy(next.pose.delta,movement.delta,sizeof movement.delta);
    memcpy(next.requested_position,movement.position,sizeof movement.position);
    next.playback.model_flags=next.pose.flags;
    next.actor.actor_flags=clock.state;next.actor.core.flags=clock.core_flags;
    next.actor.core.header_flags=clock.events;
    next.animation_events=clock.events;
    free(a->poses);*a=next;return 0;
}

int messiah_world_actor_check_triggers(MessiahWorldActors *w,uint64_t handle,
    uint64_t player,uint32_t scene_token,MessiahTriggerScene *scene,
    MessiahTriggerPass *pass,MessiahTriggerCameraControls *controls,float target[3],
    const MessiahTriggerObjectBindings *objects,size_t budget,MessiahTriggerSceneReport *report) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || !a->position.valid || a->scene!=scene_token || !scene || !pass ||
        !controls || !target || !report || (player && !messiah_world_actor_get(w,player))) return -1;
    MessiahTriggerActor actor={0};
    memcpy(actor.position,a->position.positions[0],sizeof actor.position);
    memcpy(actor.previous,a->position.positions[3],sizeof actor.previous);
    memcpy(actor.normal,a->trigger_normal,sizeof actor.normal);
    actor.body_offset[0]=a->body_offset_xz[0];actor.body_offset[1]=a->actor.core.body_offset;
    actor.body_offset[2]=a->body_offset_xz[1];actor.body_radius=a->actor.core.body_radius;
    for (unsigned i=0;i<3;++i) actor.facing[i]=a->orientation[2+i*3];
    actor.core_flags=a->actor.core.flags;actor.actor_flags=a->actor.actor_flags;actor.is_player=handle==player;
    MessiahTriggerPass next=*pass;next.header_flags=a->actor.core.header_flags;
    int status=messiah_trigger_scene_check_objects(scene,&actor,&next,controls,target,budget,report,objects);
    if (!status || report->visited) {
        a->actor.core.flags=actor.core_flags;a->actor.actor_flags=actor.actor_flags;
        memcpy(a->trigger_normal,actor.normal,sizeof a->trigger_normal);*pass=next;
    }
    return status;
}

typedef struct { const MessiahWorldAISight *sight;MessiahWorldCollisionCarry carry;uint32_t material; } WorldInteraction;
static int interaction_ray(void *context,uint64_t scene,int32_t kind,
    const float start[3],const float end[3],uint32_t *flags) {
    WorldInteraction *c=context;const MessiahWorldAISight *s=c->sight;size_t selected=SIZE_MAX;
    if (s->scene_count>s->scene_budget) return -2;
    for (size_t i=0;i<s->scene_count;++i) if (s->scenes[i].owner==scene) {selected=i;break;}
    if (selected==SIZE_MAX) return -1;
    MessiahSceneMoveConfig config=s->config;config.kind=kind;config.mode=0;config.iterations=1;
    MessiahCollisionMove move={0};carry_into(&c->carry,&move);
    memcpy(move.sweep.start,start,sizeof move.sweep.start);memcpy(move.sweep.end,end,sizeof move.sweep.end);
    int status=messiah_world_move(s->scenes,s->scene_count,selected,s->scene_budget,&config,
        s->scene_workspace,s->object_workspace,&move);
    if (status) return status;
    carry_from(&c->carry,&move);*flags=move.flags;c->material=move.material_flags;return 0;
}
int messiah_world_actor_foot_ray(MessiahWorldActors *world,uint64_t handle,const MessiahWorldAISight *sight,
    const float start[3],const float end[3],uint32_t *flags,uint32_t *material) {
    MessiahWorldActor *a=messiah_world_actor_get(world,handle);
    if (!a || !sight || !start || !end || !flags || !material ||
        (sight->scene_count && !sight->scenes)) return -1;
    WorldInteraction context={sight,world->collision,0};
    int rc=interaction_ray(&context,a->scene,0,start,end,flags);
    if (rc) return rc;
    world->collision=context.carry;*material=context.material;
    return 0;
}
static uint32_t interaction_word(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
int messiah_world_actor_interaction_probe(MessiahWorldActors *w,uint64_t observer,
    uint64_t player,const uint64_t *ordered,size_t count,int16_t mask,
    const MessiahWorldAISight *sight,size_t budget,size_t limit,MessiahInteractionProbe *out) {
    MessiahWorldActor *a=messiah_world_actor_get(w,observer);
    if (!a || !a->position.valid || !a->actor.has_ai || !a->ai.valid || !out || !sight ||
        !sight->scene_workspace || !sight->object_workspace || (count && !ordered) ||
        (sight->scene_count && !sight->scenes) || (player && !messiah_world_actor_get(w,player))) return -1;
    if (count>limit/sizeof(MessiahInteractionCandidate) || count>budget) return -2;
    MessiahInteractionCandidate *items=count?calloc(count,sizeof *items):NULL;if (count && !items) return -3;
    int status=-1;size_t remaining=budget;
    for (size_t i=0;i<count;++i) {
        if (!remaining--) {status=-2;goto done;}
        for (size_t j=0;j<i;++j) {
            if (!remaining--) {status=-2;goto done;}
            if (ordered[j]==ordered[i]) goto done;
        }
        MessiahWorldActor *b=messiah_world_actor_get(w,ordered[i]);
        if (!b || !b->position.valid || (b->actor.has_ai && !b->ai.valid)) goto done;
        MessiahInteractionCandidate *v=items+i;v->handle=ordered[i];v->type=b->actor.core.type;
        memcpy(v->position,b->position.positions[0],sizeof v->position);
        v->has_ai=b->actor.has_ai;v->ai_mask=v->has_ai?interaction_word(b->ai.record+0x168):0;
        if (b->scene) {
            for (size_t j=0;j<sight->scene_count;++j) {
                if (!remaining--) {status=-2;goto done;}
                if (sight->scenes[j].owner!=b->scene) continue;
                if (v->scene_present) goto done;
                v->scene_present=1;v->scene_enabled=sight->scenes[j].enabled;
            }
            if (!v->scene_present) goto done;
        }
    }
    WorldInteraction context={sight,w->collision,0};MessiahInteractionProbe result;
    status=messiah_interaction_probe(items,count,observer,0,a->position.positions[0],a->orientation,
        interaction_word(a->ai.record+0x160),observer==player,mask,remaining,a->scene,
        interaction_ray,&context,&result);
    if (!status) {w->collision=context.carry;*out=result;}
done:
    free(items);return status;
}

int32_t messiah_player_context_action(uint32_t actor_flags,uint32_t directions,uint8_t type,int has_item) {
    int32_t action=0;
    if (actor_flags&2) action=1;
    else if (actor_flags&4) action=2;
    else if (actor_flags&0x2000) action=7;
    else if (directions&0x20000) action=6;
    if (type!=8) {
        if (directions&0x800000) {
            if (!action) action=has_item?3:4;
        } else if (has_item) action=5;
    }
    return action;
}
int messiah_world_script_flags_set(MessiahWorldActors *w,uint32_t flags) {
    return w?messiah_game_script_flags_set(&w->game,flags):-1;
}
int messiah_world_script_flag(MessiahWorldActors *w,uint16_t mode,int16_t bit) {
    return w?messiah_game_script_flag(&w->game,mode,bit):-1;
}

int messiah_world_level_index_set(MessiahWorldActors *w,uint32_t index) {
    return w?messiah_game_level_index_set(&w->game,index):-1;
}

int messiah_world_actor_aim(MessiahWorldActors *w,uint64_t handle,
    uint64_t target,int32_t mask,size_t budget) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a || (a->actor.has_ai && !a->ai.valid)) return -1;
    MessiahAIAimCandidate candidates[20],target_value;
    const MessiahAIAimCandidate *contacts[20]={0},*selected=NULL;
    float angle=0;size_t count=0;
    if (a->actor.has_ai && target) {
        MessiahWorldActor *t=messiah_world_actor_get(w,target);
        if (!t || !t->position.valid) return -1;
        memcpy(target_value.position,t->position.positions[0],sizeof target_value.position);
        selected=&target_value;memcpy(&angle,a->ai.record+0x38,4);
    } else if (a->actor.has_ai) {
        count=a->ai_contact_count;if (count>20 || count>budget) return -2;
        for (size_t i=0;i<count;++i) {
            if (!a->ai_contacts[i].handle) continue;
            MessiahWorldActor *t=messiah_world_actor_get(w,a->ai_contacts[i].handle);
            if (!t) return -1;
            candidates[i].type=t->actor.core.type;
            if (((uint32_t)mask&candidates[i].type) && (!t->position.valid || !a->position.valid)) return -1;
            memcpy(candidates[i].position,t->position.positions[0],sizeof candidates[i].position);
            contacts[i]=&candidates[i];
        }
    }
    return messiah_ai_aim(a->actor.has_ai,a->position.positions[0],a->orientation,
        selected,angle,contacts,count,mask,budget,&a->aim);
}

int messiah_world_actor_view_query(MessiahWorldActors *w,uint64_t handle,
    int32_t view_mode,int32_t *value) {
    if (!w || !value) return -1;
    size_t visited=0;int suppressed=0;
    while (handle) {
        if (++visited>w->capacity) return -1;
        MessiahWorldActor *a=messiah_world_actor_get(w,handle);if (!a) return -1;
        if (a->actor.core.type&8) {suppressed=(a->actor.core.header_flags&2)!=0;break;}
        handle=a->animation_source;
    }
    uint32_t bits=suppressed || view_mode<0?0:(uint32_t)view_mode+1;
    *value=bits<=INT32_MAX?(int32_t)bits:-1-(int32_t)(UINT32_MAX-bits);return 0;
}

int messiah_world_actor_frame_query(MessiahWorldActors *w,uint64_t handle,int32_t *value) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    const MessiahModelInstanceView *instance=a?messiah_model_instance_get(a->model_instance):NULL;
    const MessiahModelView *model=instance?messiah_model_get(instance->model):NULL;
    if (!model) return -1;
    const uint32_t *linked=NULL;
    if (!model->node_count) {
        MessiahWorldActor *source=messiah_world_actor_get(w,a->animation_source);
        if (!source) return -1;
        linked=&source->playback.phase;
    }
    return messiah_animation_frame_query(model->node_count,a->playback.phase,linked,value);
}

int messiah_world_actor_apply_rotation(MessiahWorldActors *w,uint64_t handle,
    uint8_t is_player,float camera[3]) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a) return -1;
    return messiah_pose_apply_rotation(a->actor.core.type,&a->runtime_flags186,
        a->rotation_delta,a->orientation,a->rotation_alternate,is_player,camera);
}

int messiah_world_actor_reset_offset(MessiahWorldActors *w,uint64_t handle,
    MessiahOffsetCollision collision,void *context) {
    MessiahWorldActor *a=messiah_world_actor_get(w,handle);
    if (!a) return -1;
    float z=a->feet_offset_xz[1];
    /* Original unordered comparison follows the skip branch. */
    if (!(fabs((double)z)>0.0001)) return 0;
    if (!collision) return -4;
    float offset[3]={a->feet_offset_xz[0],a->actor.core.feet_offset,z};
    float delta[3]={0,0,-z};
    int status=messiah_pose_offset_change(offset,a->position.positions[2],a->position.positions[0],
        delta,a->previous_orientation,a->orientation,collision,context);
    if (status) return status;
    a->feet_offset_xz[0]=offset[0];a->actor.core.feet_offset=offset[1];a->feet_offset_xz[1]=offset[2];
    return 0;
}
