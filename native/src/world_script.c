#include "messiah_world_actor.h"
#include "messiah_model_instance.h"
#include "messiah_vector.h"
#include <string.h>
typedef struct {
    MessiahWorldActors *world;
    uint64_t handle;
    const MessiahScriptCalls *external;
    MessiahActorVariables *globals;
    const uint8_t *data;size_t size;const MessiahWorldCameraScript *camera;
} WorldScript;
static int global_ambient(void *context,const double rgb[3]) {
    WorldScript *c=context;
    return messiah_world_set_ambient(c->world,rgb);
}
static int query_float(void *context,int16_t id,float *value) {
    WorldScript *c=context;return messiah_world_axis_query(c->world,id,value);
}
static int slope(void *context,int32_t degrees,uint16_t comparison) {
    WorldScript *c=context;
    MessiahWorldActor *actor=messiah_world_actor_get(c->world,c->handle);
    const MessiahWorldCollisionCarry *collision=messiah_world_collision_carry(c->world);
    if (!actor || !collision) return -1;
    uint32_t flag=UINT32_C(0x04000000);
    actor->actor.core.flags&=~flag;
    if (messiah_collision_slope(collision->normal[1],degrees,comparison)) actor->actor.core.flags|=flag;
    return 0;
}
static int query(void *context,int16_t id,int32_t mask,int32_t *value) {
    WorldScript *c=context;
    if (id==6) return messiah_world_random_query(c->world,value);
    if (id==5 || id==10 || id==11) return messiah_world_cheat_query(c->world,id,mask,value);
    if (id==17) return messiah_world_actor_frame_query(c->world,c->handle,value);
    if (id>=54 && id<=56) { *value=100000000;return 0; }
    if (id==53 || id==78) return messiah_world_input_query(c->world,id,mask,value);
    if (id==21) return messiah_world_key_query(c->world,mask,value);
    if (id==27 || id==28 || id==77 || id==79 || id==103) return messiah_game_query(messiah_world_game(c->world),id,mask,value);
    if (id==18 || id==44 || id==26 || id==23 || id==25)
        return messiah_world_actor_collision_query(c->world,c->handle,id,mask,value);
    MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a) return -1;
    if (id==241 && value) {
        *value=a->nearby_selected!=0;return 0;
    }
    if (id==42) {
        if (!value) return -1;
        uint32_t bits=a->previous_core_flags&(uint32_t)mask;
        *value=bits<UINT32_C(0x80000000)?(int32_t)bits:(int32_t)((int64_t)bits-INT64_C(4294967296));
        return 0;
    }
    if (id==95) return messiah_ai_aim_query(&a->aim,value);
    if (id==75 && value) {*value=a->animation_ordinal;return 0;}
    if (id==61) {
        if (!a->animation_ready || !value) return -1;
        *value=a->previous_action;return 0;
    }
    if (!messiah_actor_query(&a->actor,id,mask,value)) return 0;
    return c->external && c->external->query?
        c->external->query(c->external->context,id,mask,value):-1;
}
static int scalar_random(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;
    if (c->external && c->external->scalar_random)
        return c->external->scalar_random(c->external->context,op,size,scope);
    return messiah_world_scalar_random(c->world,op,size,scope);
}
static int material_effect(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;
    if (c->external && c->external->material_effect)
        return c->external->material_effect(c->external->context,op,size,scope);
    MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a || !scope) return -1;
    MessiahScalarScope input={scope->locals,scope->globals,scope->parameters,
        scope->local_count,scope->global_count,scope->parameter_count};
    return messiah_model_instance_effect23(a->model_instance,op,size,&input);
}
static int clear_collision_buffers(void *context) {
    WorldScript *c=context;
    if (c->external && c->external->clear_collision_buffers)
        return c->external->clear_collision_buffers(c->external->context);
    /* PC 4511b0 releases actor+1d0 on both live lists. The native collision
     * service rebuilds candidates and reads current mesh flags on every sweep.
     * There is no persistent candidate buffer to release in this backend. */
    return 0;
}
static int reset_offset(void *context) {
    WorldScript *c=context;
    if (c->external && c->external->reset_offset)
        return c->external->reset_offset(c->external->context);
    return messiah_world_actor_reset_offset(c->world,c->handle,NULL,NULL);
}
static int attached_actors(void *context,uint8_t mode) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    (void)mode;
    /* 44ac10: every mode exits unchanged on an empty chain, including mode3
     * whose final interaction requires a detached actor. Never skip live links. */
    return a && !a->attached_next?0:-1;
}
static int rotation_delta(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a || !scope) return -1;
    MessiahScalarScope view={scope->locals,scope->globals,scope->parameters,
        scope->local_count,scope->global_count,scope->parameter_count};
    return messiah_script_rotation_add(op,size,&view,a->rotation_delta);
}
static int set_frame(void *context,uint32_t phase) {
    WorldScript *c=context;
    if (c->external && c->external->set_frame)
        return c->external->set_frame(c->external->context,phase);
    MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a) return -1;
    a->playback.phase=phase;return 0;
}
static int animation_velocity(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a || !scope) return -1;
    MessiahScalarScope view={scope->locals,scope->globals,scope->parameters,
        scope->local_count,scope->global_count,scope->parameter_count};
    return messiah_script_velocity_add(op,size,&view,a->animation_velocity);
}
static int rotation_scale(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    MessiahModelInstanceView *model=a?messiah_model_instance_get(a->model_instance):NULL;
    if (!model || !scope) return -1;
    MessiahScalarScope view={scope->locals,scope->globals,scope->parameters,
        scope->local_count,scope->global_count,scope->parameter_count};
    return messiah_model_rotations_scale(&model->rotations,op,size,&view,65536);
}
static int script_flag(void *context,uint16_t mode,int16_t bit) {
    WorldScript *c=context;return messiah_world_script_flag(c->world,mode,bit);
}
static int ai_vision(void *context,uint8_t enabled) {
    WorldScript *c=context;return messiah_world_ai_vision_set(c->world,enabled);
}
static int actor_flag(void *context,uint16_t mode,uint32_t mask) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    return a?messiah_actor_flag(&a->actor,mode,mask):-1;
}
static int direction(void *context,uint16_t mode,uint32_t mask) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a) return -1;
    if (mode>=42 && mode<=44) {
        if (c->external && c->external->direction) return c->external->direction(c->external->context,mode,mask);
        MessiahWorldActor *linked=messiah_world_actor_get(c->world,a->animation_source);
        return messiah_actor_direction(&a->actor,linked?&linked->actor.core.flags:NULL,mode,mask);
    }
    return messiah_actor_direction(&a->actor,NULL,mode,mask);
}
static int state(void *context,uint16_t mode,uint32_t mask,uint32_t replacement) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a) return -1;
    if (mode==44) {
        if (c->external && c->external->state) return c->external->state(c->external->context,mode,mask,replacement);
        MessiahWorldActor *linked=messiah_world_actor_get(c->world,a->animation_source);
        return messiah_actor_state(&a->actor,linked?&linked->actor.state:NULL,mode,mask,replacement);
    }
    return messiah_actor_state(&a->actor,NULL,mode,mask,replacement);
}
static const MessiahCmpProgram * forward_lookup(void *context,uint16_t id) {
    WorldScript *c=context;
    return c->external->lookup(c->external->context,id);
}
static void forward_fault(void *context,uint16_t id,const MessiahScalarRun *report) {
    WorldScript *c=context;
    c->external->fault(c->external->context,id,report);
}
static int forward_print(void *context,const MessiahScriptPrint *output) {
    WorldScript *c=context;
    return c->external->print(c->external->context,output);
}
static int forward_camera_ground_clearance(void *context,float value) {
    WorldScript *c=context;
    if (c->external && c->external->camera_ground_clearance)
        return c->external->camera_ground_clearance(c->external->context,value);
    return messiah_world_camera_clearance_set(c->world,value);
}
static int forward_camera_sequence(void *context,const uint8_t *op,size_t size) {
    WorldScript *c=context;
    if (c->external && c->external->camera_sequence)
        return c->external->camera_sequence(c->external->context,op,size);
    const MessiahWorldCameraScript *camera=c->camera;
    if (!camera || !camera->mode || !camera->controls || !camera->main_camera ||
        (camera->controls->audio_available && !camera->sound6)) return -4;
    uintptr_t base=(uintptr_t)c->data,address=(uintptr_t)op;
    if (address<base || address-base>c->size || size>c->size-(size_t)(address-base)) return -1;
    uint64_t token;
    if (messiah_world_camera_command_token(camera->resource,(size_t)(address-base),&token)) return -1;
    uint8_t sound;
    int rc=messiah_world_camera_command_run(c->world,c->handle,token,camera->main_camera,
        camera->mode,camera->controls,&sound,camera->camera_budget);
    if (rc) return rc;
    if (sound) camera->sound6(camera->sound_context);
    return 0;
}
static int forward_camera_timeline(void *context,int32_t selector,int32_t mode,uint32_t value) {
    WorldScript *c=context;
    if (c->external && c->external->camera_timeline)
        return c->external->camera_timeline(c->external->context,selector,mode,value);
    return messiah_world_camera_timeline_control(c->world,selector,mode,value);
}
static int forward_camera_pair(void *context,uint8_t type,float distance,float angle) {
    WorldScript *c=context;
    if (c->external && c->external->camera_pair)
        return c->external->camera_pair(c->external->context,type,distance,angle);
    return messiah_world_camera_pair(c->world,type,distance,angle);
}
static int forward_spawn_action(void *context,uint32_t id) {
    WorldScript *c=context;
    return c->external->spawn_action(c->external->context,id);
}
static int vector_operation(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    MessiahActorVariables empty={0},*globals=c->globals?c->globals:&empty;
    if (!a || !scope || scope->locals!=a->actor.variables.data || scope->globals!=globals->data) return -1;
    return messiah_actor_vector_operation(op,size,&a->actor.variables,globals,
        scope->parameters,scope->parameter_count,&a->position,a->actor.core.flags);
}
static int forward_vector_operation(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;
    return c->external->vector_operation(c->external->context,op,size,scope);
}
static int forward_ai_target_check(void *context,const MessiahScriptTargetCheck *request) {
    WorldScript *c=context;
    return c->external->ai_target_check(c->external->context,request);
}
static int forward_nearby(void *context,const MessiahScriptNearby *request) {
    WorldScript *c=context;return c->external->nearby(c->external->context,request);
}
static int forward_interact(void *context,int16_t mode,int16_t mask) {
    WorldScript *c=context;return c->external->interact(c->external->context,mode,mask);
}
static int forward_check_triggers(void *context) {
    WorldScript *c=context;return c->external->check_triggers(c->external->context);
}
/* 4bcfd0 uses the current player. 4bd020 uses the calling actor. */
static int mark_enemy(void *context,int player) {
    WorldScript *c=context;
    uint64_t handle=player?messiah_world_player(c->world)->player:c->handle;
    MessiahWorldActor *a=messiah_world_actor_get(c->world,handle);
    if (!a) return -1;
    if (!a->ai.valid) return player?0:-1;
    a->ai.record[0x163]|=0x80;
    memset(a->ai.record+0x164,0xff,4);
    int32_t timer=-30;
    memcpy(a->ai.record+0x14,&timer,4);
    return 0;
}
static int forward_ai_update(void *context) {
    WorldScript *c=context;
    return c->external->ai_update(c->external->context);
}
static int forward_light_operation(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;
    return c->external->light_operation(c->external->context,op,size,scope);
}
static int forward_aim(void *context,int32_t mask,float unused) {
    WorldScript *c=context;return c->external->aim(c->external->context,mask,unused);
}
static int forward_init_actor(void *context,const uint8_t *op,size_t size,const MessiahMutableScalarScope *scope) {
    WorldScript *c=context;
    return c->external->init_actor(c->external->context,op,size,scope);
}
static int sound_snapshot(WorldScript *c,const MessiahScriptSound *request,MessiahScriptSound *next) {
    *next=*request;next->owner=c->handle;
    MessiahWorldActor *a=messiah_world_actor_get(c->world,c->handle);
    if (!a) return -1;
    if (request->type==57 || ((request->type==44 || request->type==77) && request->actor_position)) return 0;
    if (request->actor_position) {
        if (!a->position.valid) return -1;
        memcpy(next->position,a->position.positions[0],12);next->position_valid=1;return 0;
    }
    MessiahActorVariables *variables;
    if (request->position_space==MESSIAH_VARIABLE_LOCAL) variables=&a->actor.variables;
    else if (request->position_space==MESSIAH_VARIABLE_GLOBAL) variables=c->globals;
    else return 0; /* Immediate token requires an explicit external resolver. */
    uint8_t *payload;
    if (messiah_actor_variable_vector(variables,request->position_index,&payload)) return -1;
    memcpy(next->position,payload,12);next->position_valid=1;return 0;
}
static int forward_sound_playing(void *context,const MessiahScriptSound *request,int *playing) {
    WorldScript *c=context;MessiahScriptSound next;
    if (sound_snapshot(c,request,&next)) return -1;
    return c->external->sound_playing(c->external->sound_context?c->external->sound_context:c->external->context,&next,playing);
}
static int forward_sound(void *context,const MessiahScriptSound *request) {
    WorldScript *c=context;MessiahScriptSound next;
    if (sound_snapshot(c,request,&next)) return -1;
    return c->external->sound(c->external->sound_context?c->external->sound_context:c->external->context,&next);
}
int messiah_world_actor_run_script_camera(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *data,size_t size,const MessiahCmpProgram *program,
    MessiahActorVariables *globals,const MessiahScriptCalls *external,
    const MessiahWorldCameraScript *camera,size_t *budget,MessiahScalarRun *report) {
    MessiahWorldActor *a=messiah_world_actor_get(world,handle);
    if (!a || (globals && (globals->size>globals->capacity || globals->count>globals->size/8 ||
        (globals->size && !globals->data)))) return -1;
    WorldScript context={world,handle,external,globals,data,size,camera};
    MessiahScriptCalls calls={.context=&context,.max_call_depth=external?external->max_call_depth:1,
        .camera_timeline=forward_camera_timeline,.camera_pair=forward_camera_pair,.camera_ground_clearance=forward_camera_ground_clearance,
        .global_ambient=global_ambient,.query=query,.query_float=query_float,.scalar_random=scalar_random,.material_effect=material_effect,.vector_operation=vector_operation,.clear_collision_buffers=clear_collision_buffers,.reset_offset=reset_offset,.attached_actors=attached_actors,.rotation_delta=rotation_delta,.animation_velocity=animation_velocity,.set_frame=set_frame,.rotation_scale=rotation_scale,.script_flag=script_flag,.ai_vision=ai_vision,.actor_flag=actor_flag,.direction=direction,.state=state};
    calls.slope=slope;
    calls.mark_enemy=mark_enemy;
    if (camera) calls.camera_sequence=forward_camera_sequence;
    if (external) {
        calls.suppress_print=external->suppress_print;
        calls.sound_available=external->sound_available;
        if (external->sound) calls.sound=forward_sound;
        if (external->sound_playing) calls.sound_playing=forward_sound_playing;
        if (external->lookup) calls.lookup=forward_lookup;
        if (external->fault) calls.fault=forward_fault;
        if (external->print) calls.print=forward_print;
        if (external->camera_ground_clearance) calls.camera_ground_clearance=forward_camera_ground_clearance;
        if (external->camera_sequence) calls.camera_sequence=forward_camera_sequence;
        if (external->camera_pair) calls.camera_pair=forward_camera_pair;
        if (external->spawn_action) calls.spawn_action=forward_spawn_action;
        if (external->vector_operation) calls.vector_operation=forward_vector_operation;
        if (external->ai_target_check) calls.ai_target_check=forward_ai_target_check;
        if (external->nearby) calls.nearby=forward_nearby;
        if (external->interact) calls.interact=forward_interact;
        if (external->check_triggers) calls.check_triggers=forward_check_triggers;
        if (external->ai_update) calls.ai_update=forward_ai_update;
        if (external->light_operation) calls.light_operation=forward_light_operation;
        if (external->aim) calls.aim=forward_aim;
        if (external->init_actor) calls.init_actor=forward_init_actor;
    }
    MessiahMutableScalarScope scope={a->actor.variables.data,globals?globals->data:NULL,NULL,
        a->actor.variables.count,globals?globals->count:0,0};
    return messiah_run_script_calls(data,size,program,&scope,&a->actor.model,&calls,budget,report);
}

int messiah_world_actor_run_script(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *data,size_t size,const MessiahCmpProgram *program,
    MessiahActorVariables *globals,const MessiahScriptCalls *external,
    size_t *budget,MessiahScalarRun *report) {
    return messiah_world_actor_run_script_camera(world,handle,data,size,program,globals,external,NULL,budget,report);
}
