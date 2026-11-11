/* Host-only bounded scalar script probe. Does not launch the original engine. */
#include "messiah_runtime.h"
#include "messiah_actor.h"
#include "messiah_ai.h"
#include "messiah_camera.h"
#include "messiah_game.h"
#include "messiah_vector.h"
#include "messiah_3dx.h"
#include "messiah_scene_collision.h"
#include "messiah_action_animation.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

typedef struct CachedAnimation {
    uint16_t id; const uint8_t *record; MessiahActionAnimations resources;
    struct CachedAnimation *next;
} CachedAnimation;
typedef struct CachedProgram {
    uint16_t id; MessiahCmpProgram program; struct CachedProgram *next;
} CachedProgram;
typedef struct { const uint8_t *data; size_t size; CachedProgram *head; MessiahActorInstance *actor; MessiahCmpAction *actions; size_t action_count; MessiahCameraState *camera; MessiahCameraControls *camera_controls; MessiahGameState *game;
    CachedAnimation *animations; MessiahAnimationArchive archive;
    MessiahAnimationPlayback playback; MessiahAnimationRandom random;
    uint16_t previous_action;uint8_t animation_ordinal;
    uint8_t *animation_index,*animation_data;
    uint16_t header_radius;int16_t header_offset;
    MessiahActorVariables *local_variables,*global_variables;
    MessiahActorPosition position;
    MessiahCollisionState collision;
    MessiahAIState ai;
    int startup_probe; int32_t init_code, initiated;
} ProgramCache;
static void release_program(MessiahCmpProgram *p) {
    free(p->records); free(p->links); free(p->commands); free(p->operations);
}
static const MessiahCmpProgram *lookup(void *context,uint16_t id) {
    ProgramCache *cache=context;
    for (CachedProgram *entry=cache->head;entry;entry=entry->next)
        if (entry->id==id) return &entry->program;
    size_t ordinal;
    if (messiah_cmp_find_subroutine(cache->data,cache->size,id,&ordinal)) return NULL;
    CachedProgram *entry=calloc(1,sizeof(*entry)); if (!entry) return NULL;
    MessiahCmpProgram *p=&entry->program;
    int query=messiah_cmp_load_program(cache->data,cache->size,ordinal,p);
    if (query!=0 && query!=-2) { free(entry); return NULL; }
    p->command_capacity=p->command_count; p->operation_capacity=p->operation_count;
    p->records=malloc(p->command_count*32+1); p->links=malloc(p->command_count*sizeof(*p->links)+1);
    p->commands=malloc(p->command_count*sizeof(*p->commands)+1);
    p->operations=malloc(p->operation_count*sizeof(*p->operations)+1);
    if (!p->records || !p->links || !p->commands || !p->operations ||
        messiah_cmp_load_program(cache->data,cache->size,ordinal,p)) {
        release_program(p); free(entry); return NULL;
    }
    entry->id=id; entry->next=cache->head; cache->head=entry;
    fprintf(stderr,"Resolved CallSub id=%u program=%zu\n",(unsigned)id,ordinal);
    return p;
}
static void call_fault(void *context,uint16_t id,const MessiahScalarRun *report) {
    ProgramCache *cache=context;
    fprintf(stderr,"CallSub fault id=%u stage=%d command=%zu operation=%zu\n",
            (unsigned)id,report->failure,report->fault_command,report->fault_operation);
    for (CachedProgram *entry=cache->head;entry;entry=entry->next) {
        if (entry->id!=id || report->failure!=2 || report->fault_operation>=entry->program.operation_count) continue;
        MessiahCmpSpan span=entry->program.operations[report->fault_operation];
        if (span.offset<=cache->size && cache->size-span.offset>=32)
            fprintf(stderr,"Nested operation type=%u flags=%u serialized_offset=%zu\n",
                cache->data[span.offset],cache->data[span.offset+1],span.offset);
        break;
    }
}
static int unavailable_query(void *context,int16_t id,int32_t mask,int32_t *value) {
    ProgramCache *cache=context;
    if (cache->startup_probe && (id==104 || id==105)) {
        *value=id==104?cache->init_code:cache->initiated;
        fprintf(stderr,"startup_snapshot query=%d value=%d\n",id,*value);
        return 0;
    }
    /* Original VOAction reads unsigned actor+0x184 and ignores the mask.
     * This cache owns history only when the real SpawnAction service is active. */
    if (id==61 && cache->playback.action && value) {
        *value=cache->previous_action;return 0;
    }
    if (!messiah_collision_query(&cache->collision,id,mask,value)) return 0;
    if (cache->game && !messiah_game_query(cache->game,id,mask,value)) return 0;
    if (cache->actor && id==59 && !messiah_actor_action_query(cache->actor,cache->data,
        cache->size,cache->actions,cache->action_count,mask,value)) return 0;
    if (cache->actor && !messiah_actor_query(cache->actor,id,mask,value)) return 0;
    fprintf(stderr,"Engine query unavailable: id=%d mask=%d (service not initialized or implemented)\n",(int)id,(int)mask);
    return -1;
}

static int ai_update(void *context) {
    ProgramCache *cache=context;
    if (!cache->actor || !cache->ai.valid) return -1;
    const uint8_t *header=cache->data+cache->actor->definition.header_offset;
    unsigned raw=header[28]|(unsigned)header[29]<<8;
    int16_t initial_health=(int16_t)(raw<32768?(int)raw:(int)raw-65536);
    MessiahAIWorldActor world={&cache->ai,cache->actor->core.flags,cache->actor->core.type,SIZE_MAX,SIZE_MAX},scratch;
    MessiahAIUpdate next;
    int status=messiah_ai_update(&world,1,0,cache->actor->core.health,initial_health,
        SIZE_MAX,SIZE_MAX,NULL,&scratch,1,1000,&next);
    if (status) return status;
    cache->ai=next.state;
    fprintf(stderr,"AIupdateAIvars completed: explicit isolated actor world, no targets or linked actors\n");
    return 0;
}

static int actor_flag(void *context,uint16_t mode,uint32_t mask) {
    ProgramCache *cache=context;
    return messiah_actor_flag(cache->actor,mode,mask);
}
static int direction(void *context,uint16_t mode,uint32_t mask) {
    ProgramCache *cache=context;
    return messiah_actor_direction(cache->actor,NULL,mode,mask);
}
static int state(void *context,uint16_t mode,uint32_t mask,uint32_t replacement) {
    ProgramCache *cache=context;
    return messiah_actor_state(cache->actor,NULL,mode,mask,replacement);
}
static int camera_clearance(void *context,float value) {
    ProgramCache *cache=context;
    return messiah_camera_ground_clearance(cache->camera,value);
}
static int camera_pair(void *context,uint8_t type,float distance,float angle) {
    ProgramCache *cache=context;
    return messiah_camera_pair(cache->camera,cache->camera_controls,type,distance,angle);
}
static CachedAnimation *animation(ProgramCache *cache,uint32_t id) {
    for (CachedAnimation *a=cache->animations;a;a=a->next) if (a->id==id) return a;
    const MessiahCmpAction *action=NULL;
    for (size_t i=0;i<cache->action_count;++i) if (cache->actions[i].id==id) {action=cache->actions+i;break;}
    if (!action) return NULL;
    CachedAnimation *a=calloc(1,sizeof(*a));if (!a) return NULL;
    int status=messiah_action_animations_build(cache->data,cache->size,action,&cache->archive,&a->resources);
    if (status && status!=-2) {free(a);return NULL;}
    MessiahActionAnimations *r=&a->resources;
    r->part_capacity=r->part_count;r->group_capacity=r->group_count;
    r->parts=calloc(r->part_count?r->part_count:1,sizeof(*r->parts));
    r->groups=calloc(r->group_count?r->group_count:1,sizeof(*r->groups));
    if (!r->parts || !r->groups || messiah_action_animations_build(cache->data,cache->size,action,&cache->archive,r)) {
        free(r->parts);free(r->groups);free(a);return NULL;
    }
    a->id=(uint16_t)id;a->record=cache->data+action->record_offset;a->next=cache->animations;cache->animations=a;
    fprintf(stderr,"Prepared action=%u animation_parts=%zu groups=%zu\n",a->id,r->part_count,r->group_count);
    return a;
}
static int spawn_action(void *context,uint32_t id) {
    ProgramCache *cache=context;
    if (!cache->actor) return -1;
    MessiahActorInstance *actor=cache->actor;
    CachedAnimation *next=NULL;
    if (id && id!=actor->current_action && !((actor->state&0x400000) && actor->core.health>0)) {
        next=animation(cache,id);if (!next) return -1;
    }
    int result=messiah_actor_spawn_action(actor,&cache->playback,&cache->random,id,
        next?next->record:NULL,next?&next->resources:NULL,actor->has_ai?actor->ai_class:0,
        cache->header_radius,cache->header_offset,&cache->previous_action,&cache->animation_ordinal);
    fprintf(stderr,"SpawnAction requested=%u result=%d current=%u previous=%u group=%u phase=%u blend=%u\n",
        id,result,actor->current_action,cache->previous_action,cache->animation_ordinal,cache->playback.phase,cache->playback.blend_left);
    return result;
}
static uint8_t *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long length=ftell(f);
    if (length<0 || length>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);uint8_t *bytes=malloc(length? (size_t)length:1);
    if (!bytes || fread(bytes,1,(size_t)length,f)!=(size_t)length) {free(bytes);fclose(f);return NULL;}
    fclose(f);*size=(size_t)length;return bytes;
}
static uint8_t *animation_file(const char *directory,const char *name,size_t *size) {
    size_t n=strlen(directory)+strlen(name)+2;char *path=malloc(n);if (!path) return NULL;
    snprintf(path,n,"%s/%s",directory,name);
    uint8_t *bytes=read_blob(path,size);free(path);return bytes;
}
/* Explicit diagnostic: constructor shape plus an enabled ground query before
 * script invocation, not a claim that the original scheduler ran this order. */
static int ground_snapshot(ProgramCache *cache,const char *path,uint16_t owner_flags) {
    size_t size=0,maximum=1;int result=-1;
    uint8_t *data=read_blob(path,&size);
    MessiahMesh *meshes=NULL;MessiahTexture *textures=NULL;
    MessiahCollisionNode *nodes=NULL;size_t *stack=NULL;uint16_t *ids=NULL;
    if (!data || size<128 || !cache->position.valid || !cache->playback.action ||
        (cache->playback.action[3]&16)) goto done;
    unsigned nm=data[2]|(unsigned)data[3]<<8,nt=data[16]|(unsigned)data[17]<<8;
    meshes=calloc(nm?nm:1,sizeof(*meshes));textures=calloc(nt?nt:1,sizeof(*textures));
    Messiah3dx view;
    if (!meshes || !textures || messiah_3dx_open(&view,data,size,meshes,nm,textures,nt)) goto done;
    for (unsigned i=0;i<=nm;++i) {
        const uint8_t *tree;size_t bytes,count,consumed;
        if (messiah_3dx_collision_tree(&view,i,&tree,&bytes)) goto done;
        int status=messiah_collision_tree_load(tree,bytes,NULL,0,&count,&consumed);
        if ((status && status!=-2) || count>1000000) goto done;
        if (count>maximum) maximum=count;
    }
    nodes=calloc(maximum*2,sizeof(*nodes));stack=calloc(maximum*2,sizeof(*stack));
    ids=calloc(maximum*2,sizeof(*ids));
    if (!nodes || !stack || !ids) goto done;
    MessiahCollisionWorkspace a={nodes,maximum,stack,maximum,ids,maximum};
    MessiahCollisionWorkspace b={nodes+maximum,maximum,stack+maximum,maximum,ids+maximum,maximum};
    MessiahSceneMoveConfig config={1,owner_flags,0,1,1,maximum,maximum,maximum};
    MessiahCollisionMove move={0};
    float offset[3]={0,cache->actor->core.feet_offset,0};
    /* Constructor +0x30 is the third position slot; +0x1b0 is header+38. */
    result=messiah_scene_ground_check(&view,&config,&a,&b,cache->position.positions[2],
        offset,cache->actor->core.feet_radius,&move,&cache->collision);
    if (!result) fprintf(stderr,"Explicit constructor ground snapshot: offset=0,%g,0 feet_radius=%u owner_flags=%u queries=%u contacts=%u material=0x%08x; static scene, before scripts, no scheduler/actor displacement\n",
        offset[1],cache->actor->core.feet_radius,owner_flags,move.queries,move.contacts,cache->collision.material_flags);
 done:
    free(ids);free(stack);free(nodes);free(textures);free(meshes);free(data);return result;
}
static int animation_snapshot(ProgramCache *cache,const char *directory,const uint32_t seeds[3]) {
    size_t index_size=0,data_size=0;
    cache->animation_index=animation_file(directory,"anim.idx",&index_size);
    cache->animation_data=animation_file(directory,"anim.dta",&data_size);
    if (!cache->animation_index || !cache->animation_data ||
        messiah_animation_archive_open(&cache->archive,cache->animation_index,index_size,cache->animation_data,data_size)) return -1;
    memcpy(cache->random.words,seeds,sizeof(cache->random.words));
    CachedAnimation *initial=animation(cache,cache->actor->current_action);if (!initial) return -1;
    size_t selected;
    if (messiah_action_animation_select(initial->resources.groups,initial->resources.group_count,&cache->random,
        cache->actor->has_ai?cache->actor->ai_class:0,cache->actor->core.flags,&selected,&cache->animation_ordinal) ||
        (initial->resources.group_count && selected==SIZE_MAX)) return -1;
    cache->playback.action=initial->record;cache->playback.group=initial->resources.group_count?initial->resources.groups+selected:NULL;
    cache->playback.current_action=cache->actor->current_action;
    cache->playback.body_radius=cache->actor->core.body_radius;cache->playback.body_offset=cache->actor->core.body_offset;
    cache->playback.rotation[0]=cache->playback.rotation[4]=cache->playback.rotation[8]=1;
    const uint8_t *header=cache->data+cache->actor->definition.header_offset;
    cache->header_radius=(uint16_t)(header[32]|(uint16_t)header[33]<<8);
    uint32_t offset=header[34]|(uint32_t)header[35]<<8;
    cache->header_offset=(int16_t)(offset<32768?(int32_t)offset:(int32_t)offset-65536);
    fprintf(stderr,"Explicit animation snapshot: input RNG=%u,%u,%u initial_group=%zu phase=0 blend=0 rotation=identity; no linked actors, scheduler or pose playback\n",seeds[0],seeds[1],seeds[2],selected);
    return 0;
}
static int vector_operation(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope) {
    ProgramCache *cache=context;
    if (!cache->local_variables || !cache->global_variables ||
        scope->locals!=cache->local_variables->data || scope->globals!=cache->global_variables->data) return -1;
    if (size==32 && op[10]==15 && !op[11] && !cache->position.valid)
        fprintf(stderr,"Vector settoactorpos unavailable: actor world position not initialized\n");
    return messiah_vector_operation(op,size,cache->local_variables,cache->global_variables,
        scope->parameters,scope->parameter_count,&cache->position);
}
/* Decode only. Fresh startup calls the immediate constructor at the already
 * selected global spawn; saved startup has a separate restore branch. */
static int startup_request(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope) {
    ProgramCache *cache=context;MessiahScriptInitActor request;
    if (messiah_script_init_actor_decode(op,size,cache->local_variables,
        cache->global_variables,scope->parameters,scope->parameter_count,&request)) return -1;
    fprintf(stderr,"startup_request actor=%d special_startup=%u scene=%.*s angles=%g,%g,%g has_script=%u script=%d\n",
        request.actor_id,request.startup,(int)request.scene_length,
        request.scene_name?(const char *)request.scene_name:"",
        request.angles[0],request.angles[1],request.angles[2],request.has_script,request.script);
    fprintf(stderr,"BLOCKED: immediate actor constructor/player startup or saved-state restore unavailable; no actor created, no angle post-write, no skipped operation\n");
    return -1;
}
static int script_print(void *context,const MessiahScriptPrint *output) {
    (void)context;
    if (fwrite(output->text,1,output->length,stderr)!=output->length) return -1;
    if (output->has_value) return fprintf(stderr,"%6.2f\n",output->value)<0?-1:0;
    return fputc('\n',stderr)==EOF?-1:0;
}

static int number(const char *text,size_t *out) {
    if (!*text || *text=='-') return -1;
    char *end; errno=0; unsigned long long value=strtoull(text,&end,10);
    if (errno || *end || value>SIZE_MAX) return -1;
    *out=(size_t)value; return 0;
}
int main(int argc,char **argv) {
    size_t ordinal,invocations=1,startup_id=0,init_code=0,initiated=0;
    int startup_mode=argc==6 && !strcmp(argv[2],"--startup");
    if (startup_mode) {
        if (number(argv[3],&startup_id) || startup_id>UINT16_MAX ||
            number(argv[4],&init_code) || init_code>INT32_MAX ||
            number(argv[5],&initiated) || initiated>INT32_MAX) return 2;
        argv[2]="0";argc=3;
    }
    int actor_mode=(argc==5 || argc==6 || argc==10 || argc==11 || argc==12) && !strcmp(argv[2],"--actor");
    int has_animations=actor_mode && (argc==10 || argc==11 || argc==12);
    const char *spawn_file=actor_mode && (argc==11 || argc==12)?argv[10]:NULL;
    int has_ground=actor_mode && argc==12;size_t ground_owner_flags=0;
    if (has_ground && (number(argv[11],&ground_owner_flags) || ground_owner_flags>UINT16_MAX)) return 2;
    const char *animation_directory=has_animations?argv[6]:NULL;uint32_t seeds[3]={0};
    if (has_animations) for (unsigned i=0;i<3;++i) {
        size_t value;if (number(argv[7+i],&value) || value>UINT32_MAX) return 2;
        seeds[i]=(uint32_t)value;
    }
    int has_counter=actor_mode && (argc==6 || argc==10 || argc==11 || argc==12);size_t counter_snapshot=0;
    if (has_counter && (number(argv[5],&counter_snapshot) || counter_snapshot>UINT32_MAX)) return 2;
    int32_t actor_id=0;
    if (actor_mode) {
        char *end;errno=0;long value=strtol(argv[3],&end,10);
        if (errno || !*argv[3] || *end || value<INT16_MIN || value>INT16_MAX) return 2;
        actor_id=(int32_t)value;
        /* Normalize existing invocation parsing; actual ordinal resolved below. */
        argv[2]="0";argv[3]=argv[4];argc=4;
    }
    if (argc<3 || argc>4 || number(argv[2],&ordinal) ||
        (argc==4 && number(argv[3],&invocations)) || !invocations || invocations>100000) {
        fprintf(stderr,"Startup probe: %s Messiah.cmp --startup subroutine-id init-code initiated-code (explicit snapshots)\n",argv[0]);
        fprintf(stderr,"Usage: %s Messiah.cmp program-ordinal [invocations:1..100000] OR Messiah.cmp --actor signed-id invocations [game-counter-snapshot:u32 [animation-directory seed0:u32 seed1:u32 seed2:u32 [spawn-set.3dx [ground-owner-flags:u16]]]]\n",argv[0]); return 2;
    }
    FILE *file=fopen(argv[1],"rb");
    if (!file) { perror("CMP open"); return 1; }
    if (fseek(file,0,SEEK_END)) { fclose(file); return 1; }
    long length=ftell(file);
    if (length<0 || length>256*1024*1024) { fclose(file); return 1; }
    rewind(file); size_t size=(size_t)length;
    uint8_t *data=malloc(size?size:1);
    if (!data || fread(data,1,size,file)!=size) { free(data); fclose(file); return 1; }
    fclose(file);
    int result=1; uint8_t *locals=NULL,*globals=NULL;
    MessiahActorVariables global_variables={0},local_variables={0};
    MessiahGameState game={0};
    if (has_counter) {
        messiah_game_counter_set(&game,(uint32_t)counter_snapshot);
        fprintf(stderr,"Explicit game-counter snapshot=%u (no scheduler advancement)\n",game.counter);
    }
    MessiahCameraState camera={0};
    MessiahCameraControls camera_controls={1,0,0}; /* Explicit probe policy; no frame/input controller yet. */
    ProgramCache cache={.data=data,.size=size,.startup_probe=startup_mode,.init_code=(int32_t)init_code,.initiated=(int32_t)initiated}; MessiahScriptCalls calls={.lookup=lookup,.context=&cache,.max_call_depth=32,
        .fault=call_fault,.query=unavailable_query,.print=script_print,.actor_flag=actor_flag,
        .direction=direction,.state=state,.camera_ground_clearance=camera_clearance,
        .camera_pair=camera_pair,.vector_operation=vector_operation,.ai_update=ai_update};
    MessiahCmpStats stats; MessiahCmpProgram program={0}; MessiahCmpProgramInfo info,global;
    MessiahActorInstance actor={0};
    if (startup_mode) {
        if (messiah_cmp_find_subroutine(data,size,(uint16_t)startup_id,&ordinal)) goto done;
        calls.init_actor=startup_request;
        fprintf(stderr,"Explicit startup probe subroutine=%zu program=%zu query104=%zu query105=%zu; global descriptors from CMP, empty inherited locals; not a recovered full new-game snapshot\n",startup_id,ordinal,init_code,initiated);
    }
    if (actor_mode) {
        int status=messiah_actor_instance_init(data,size,actor_id,&actor);
        if (status!=0 && status!=-2) { fprintf(stderr,"Actor initialization failed id=%d\n",(int)actor_id);goto done; }
        locals=malloc(actor.variables.size?actor.variables.size:1);
        if (!locals) goto done;
        actor.variables.data=locals;actor.variables.capacity=actor.variables.size;
        if (messiah_actor_instance_init(data,size,actor_id,&actor)) goto done;
        ordinal=actor.definition.program_ordinal;
        cache.actor=&actor;cache.game=&game;cache.camera=&camera;cache.camera_controls=&camera_controls;
        if (actor.has_ai) {
            if (messiah_ai_init(data+actor.definition.header_offset,size-actor.definition.header_offset,0,&cache.ai)) goto done;
            fprintf(stderr,"AI constructor snapshot initialized: serial=0 (isolated probe), owned group; no world registry or AI update yet\n");
        }
        int indexed=messiah_cmp_actions(data,size,NULL,0,&cache.action_count);
        if (indexed!=0 && indexed!=-2) goto done;
        if (cache.action_count>SIZE_MAX/sizeof(*cache.actions)) goto done;
        cache.actions=malloc(cache.action_count*sizeof(*cache.actions)+1);
        if (!cache.actions || messiah_cmp_actions(data,size,cache.actions,cache.action_count,&cache.action_count)) goto done;
        /* Reject missing initial actions before exposing constructor snapshots. */
        int found=!actor.current_action;
        for (size_t i=0;i<cache.action_count;++i) if (cache.actions[i].id==actor.current_action) found=1;
        if (!found) { fprintf(stderr,"Initial action missing: %u\n",actor.current_action);goto done; }
        if (has_animations) {
            if (animation_snapshot(&cache,animation_directory,seeds)) {fprintf(stderr,"Animation snapshot initialization failed\n");goto done;}
            if (spawn_file) {
                FILE *spawn_stream=fopen(spawn_file,"rb");uint8_t header[128];float point[3];
                if (!spawn_stream) {fprintf(stderr,"Spawn set open failed\n");goto done;}
                size_t n=fread(header,1,sizeof header,spawn_stream);fclose(spawn_stream);
                if (messiah_3dx_spawn_point(header,n,point) ||
                    messiah_actor_position_init(&cache.position,data+actor.definition.header_offset,
                        size-actor.definition.header_offset,point)) {
                    fprintf(stderr,"Spawn point absent or invalid\n");goto done;
                }
                fprintf(stderr,"Explicit spawn-set metadata: %s point=%g,%g,%g actor_position=%g,%g,%g (scene selection supplied; no world registration)\n",
                    spawn_file,point[0],point[1],point[2],cache.position.positions[0][0],cache.position.positions[0][1],cache.position.positions[0][2]);
            }
            if (has_ground && ground_snapshot(&cache,spawn_file,(uint16_t)ground_owner_flags)) {
                fprintf(stderr,"Initial ground snapshot unavailable or invalid (including disabled action gate)\n");goto done;
            }
            calls.spawn_action=spawn_action;
        }
        fprintf(stderr,"Action state: current=%u AI=%u class=0x%08x\n",actor.current_action,actor.has_ai,actor.ai_class);
        fprintf(stderr,"Actor id=%d program=%zu state=%u action=%u rank=%u locals=%zu body_radius=%u health=%d\n",
            actor_id,ordinal,actor.state,actor.initial_action,actor.rank,actor.variables.count,actor.core.body_radius,actor.core.health);
    }
    if (messiah_cmp_scan(data,size,&stats,NULL,NULL) ||
        messiah_cmp_program_info(data,size,ordinal,&info) || info.owner_kind!=(startup_mode?6u:5u) ||
        messiah_cmp_program_info(data,size,stats.programs-1,&global) || global.owner_kind!=0) {
        fprintf(stderr,"Invalid CMP or program requires an inherited/global invocation context\n"); goto done;
    }
    int query=messiah_cmp_load_program(data,size,ordinal,&program);
    if (query!=0 && query!=-2) goto done;
    program.command_capacity=program.command_count; program.operation_capacity=program.operation_count;
    program.records=malloc(program.command_count*32+1);
    program.links=malloc(program.command_count*sizeof(*program.links)+1);
    program.commands=malloc(program.command_count*sizeof(*program.commands)+1);
    program.operations=malloc(program.operation_count*sizeof(*program.operations)+1);
    if (!actor_mode && !startup_mode) {
        int status=messiah_actor_variables_from_cmp(data,size,ordinal,&local_variables);
        if (status && status!=-2) goto done;
        locals=malloc(local_variables.size?local_variables.size:1);
        if (!locals) goto done;
        local_variables.data=locals;local_variables.capacity=local_variables.size;
        if (messiah_actor_variables_from_cmp(data,size,ordinal,&local_variables)) goto done;
    }
    if (startup_mode) {locals=malloc(1);local_variables.data=locals;local_variables.capacity=1;}
    int global_status=messiah_global_variables_from_cmp(data,size,stats.programs-1,&global_variables);
    if (global_status && global_status!=-2) goto done;
    globals=malloc(global_variables.size?global_variables.size:1);
    if (!globals) goto done;
    global_variables.data=globals;global_variables.capacity=global_variables.size;
    if (messiah_global_variables_from_cmp(data,size,stats.programs-1,&global_variables)) goto done;
    if (!program.records || !program.links || !program.commands || !program.operations || !locals || !globals ||
        messiah_cmp_load_program(data,size,ordinal,&program)) goto done;
    cache.local_variables=actor_mode?&actor.variables:&local_variables;cache.global_variables=&global_variables;
    MessiahMutableScalarScope scope={locals,globals,NULL,startup_mode?0:info.variable_count,global.variable_count,0};
    MessiahModelState model={{1,1,1}}; /* Explicit diagnostic initial state, not an actor default claim. */
    if (actor_mode) model=actor.model;
    size_t operations=0,conditions=0;
    for (size_t i=0;i<invocations;++i) {
        size_t budget=1000000; MessiahScalarRun report;
        if (messiah_run_script_calls(data,size,&program,&scope,&model,&calls,&budget,&report)) {
            fprintf(stderr,"Stopped invocation=%zu stage=%d command=%zu operation=%zu completed_operations=%zu\n",
                i,report.failure,report.fault_command,report.fault_operation,report.operations);
            if (report.failure==2 && report.fault_operation<program.operation_count) {
                MessiahCmpSpan span=program.operations[report.fault_operation];
                if (span.offset<=size && size-span.offset>=32)
                    fprintf(stderr,"Operation type=%u flags=%u subcode=%u call_code=%u serialized_offset=%zu\n",
                        data[span.offset],data[span.offset+1],data[span.offset+10]|(unsigned)data[span.offset+11]<<8,
                        data[span.offset]==4?(unsigned)data[span.offset+4]|(unsigned)data[span.offset+5]<<8:0,span.offset);
            }
            if (camera.valid&MESSIAH_CAMERA_GROUND_CLEARANCE) fprintf(stderr,"Camera ground clearance=%g (script property only)\n",camera.ground_clearance);
            if (camera.valid&MESSIAH_CAMERA_PAIR) fprintf(stderr,"Camera desired=%g,%g (script properties only)\n",camera.distance,camera.angle);
            if (camera.valid&MESSIAH_CAMERA_TARGET_PAIR) fprintf(stderr,"Camera target desired=%g,%g (script properties only)\n",camera.target_distance,camera.target_angle);
            fprintf(stderr,"ModelAmbient=%g,%g,%g (probe starts at 1,1,1)\n",model.ambient[0],model.ambient[1],model.ambient[2]); goto done;
        }
        operations+=report.operations; conditions+=report.conditions;
    }
    printf("PASS scalar program=%zu invocations=%zu commands=%zu conditions=%zu operations=%zu\n",
           ordinal,invocations,program.command_count,conditions,operations);
    puts("Scalar probe only; this is not gameplay or PS4 execution."); result=0;
 done:
    while (cache.head) {
        CachedProgram *next=cache.head->next; release_program(&cache.head->program);
        free(cache.head); cache.head=next;
    }
    free(program.records); free(program.links); free(program.commands); free(program.operations);
    while (cache.animations) {
        CachedAnimation *next=cache.animations->next;
        free(cache.animations->resources.parts);free(cache.animations->resources.groups);
        free(cache.animations);cache.animations=next;
    }
    free(cache.animation_index);free(cache.animation_data);
    free(cache.actions); free(locals); free(globals); free(data); return result;
}
