/* Host startup resource preflight. Geometry readiness is not scene activation. */
#include "messiah_scn.h"
#include "messiah_3dx.h"
#include "messiah_collision.h"
#include "messiah_world_actor.h"
#include "messiah_pose.h"
#include "messiah_model_mesh.h"
#include "messiah_camera.h"
#include "messiah_vector.h"
#include <inttypes.h>
#include <math.h>
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

typedef struct {
    char *path;
    uint8_t *bytes;
    MessiahMesh *meshes;
    MessiahTexture *textures;
    Messiah3dx model;
    MessiahSceneObjectRegistration *object_states;
    size_t tree_nodes;
} Scene;

static uint8_t *read_blob(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");
    if (!f) return NULL;
    if (fseek(f,0,SEEK_END)) {fclose(f);return NULL;}
    long n=ftell(f);
    if (n<0 || n>256*1024*1024) {fclose(f);return NULL;}
    rewind(f);
    uint8_t *p=malloc(n?(size_t)n:1);
    if (!p || fread(p,1,(size_t)n,f)!=(size_t)n) {free(p);fclose(f);return NULL;}
    fclose(f);*size=(size_t)n;return p;
}

/* Windows assets use case-insensitive filenames. Ambiguity is an error,
 * rather than dependence on directory iteration order on a Linux host. */
static char *resolve(const char *directory,const char *name) {
    if (strchr(name,'/') || strchr(name,'\\') || !strcmp(name,".") || !strcmp(name,"..")) return NULL;
    DIR *dir=opendir(directory);if (!dir) return NULL;
    char *path=NULL;struct dirent *entry;
    while ((entry=readdir(dir))) {
        if (strcasecmp(entry->d_name,name)) continue;
        if (path) {free(path);path=NULL;break;}
        size_t n=strlen(directory)+strlen(entry->d_name)+2;
        path=malloc(n);if (!path) break;
        snprintf(path,n,"%s/%s",directory,entry->d_name);
    }
    closedir(dir);return path;
}

static int prepare(Scene *scene) {
    size_t size=0;
    scene->bytes=read_blob(scene->path,&size);
    if (!scene->bytes || size<128) return -1;
    const uint8_t *p=scene->bytes;
    unsigned meshes=p[2]|(unsigned)p[3]<<8,textures=p[16]|(unsigned)p[17]<<8;
    scene->meshes=calloc(meshes?meshes:1,sizeof(*scene->meshes));
    scene->textures=calloc(textures?textures:1,sizeof(*scene->textures));
    if (!scene->meshes || !scene->textures || messiah_3dx_open(&scene->model,p,size,
        scene->meshes,meshes,scene->textures,textures)) return -1;
    scene->object_states=calloc(meshes?meshes:1,sizeof *scene->object_states);
    if (!scene->object_states) return -1;
    for (unsigned i=0;i<meshes;++i) {
        size_t offset=scene->meshes[i].object_offset;
        if (offset>size || size-offset<216) return -1;
        const uint8_t *record=p+offset;
        uint32_t flags=(uint32_t)record[204]|(uint32_t)record[205]<<8|
            (uint32_t)record[206]<<16|(uint32_t)record[207]<<24;
        scene->object_states[i]=(MessiahSceneObjectRegistration){i+1,flags,record[215]};
    }
    for (unsigned i=0;i<=meshes;++i) {
        const uint8_t *tree;size_t bytes,count=0,consumed=0;
        if (messiah_3dx_collision_tree(&scene->model,i,&tree,&bytes)) return -1;
        int status=messiah_collision_tree_load(tree,bytes,NULL,0,&count,&consumed);
        if ((status && status!=-2) || count>1000000) return -1;
        MessiahCollisionNode *nodes=calloc(count?count:1,sizeof(*nodes));
        if (!nodes) return -1;
        status=messiah_collision_tree_load(tree,bytes,nodes,count,&count,&consumed);
        free(nodes);
        if (status) return -1;
        scene->tree_nodes+=count;
    }
    return 0;
}

/* Original actor program diagnostic. No invented game clock or AI world. */
typedef struct ScriptProgram {
    uint16_t id;MessiahCmpProgram program;struct ScriptProgram *next;
} ScriptProgram;
typedef struct {
    ScriptProgram *programs;
    MessiahWorldAISight sight;
    MessiahWorldActors *world;uint64_t handle;
    const MessiahAnimationArchive *archive;MessiahAnimationRandom *random;
    MessiahActorVariables *globals;
    MessiahCameraState camera;
    MessiahCameraControls controls;
    MessiahTriggerScene *triggers;uint32_t trigger_scene_token;
    MessiahTriggerPass trigger_pass;MessiahTriggerCameraControls trigger_controls;
    float trigger_target[3];
    MessiahObjectQueue object_queue;uint64_t *object_handles;
    MessiahWorldActor *actor;
    const uint8_t *data;
    size_t size,action_count;
    const MessiahCmpAction *actions;
} ScriptServices;
static void script_program_free(MessiahCmpProgram *p) {
    free(p->records);free(p->links);free(p->commands);free(p->operations);
}
static const MessiahCmpProgram *script_lookup(void *context,uint16_t id) {
    ScriptServices *c=context;
    for (ScriptProgram *p=c->programs;p;p=p->next) if (p->id==id) return &p->program;
    size_t ordinal;
    if (messiah_cmp_find_subroutine(c->data,c->size,id,&ordinal)) return NULL;
    ScriptProgram *entry=calloc(1,sizeof *entry);if (!entry) return NULL;
    MessiahCmpProgram *p=&entry->program;
    int status=messiah_cmp_load_program(c->data,c->size,ordinal,p);
    if (status && status!=-2) {free(entry);return NULL;}
    p->command_capacity=p->command_count;p->operation_capacity=p->operation_count;
    p->records=calloc(p->command_count?p->command_count:1,32);
    p->links=calloc(p->command_count?p->command_count:1,sizeof *p->links);
    p->commands=calloc(p->command_count?p->command_count:1,sizeof *p->commands);
    p->operations=calloc(p->operation_count?p->operation_count:1,sizeof *p->operations);
    if (!p->records || !p->links || !p->commands || !p->operations ||
        messiah_cmp_load_program(c->data,c->size,ordinal,p)) {
        script_program_free(p);free(entry);return NULL;
    }
    entry->id=id;entry->next=c->programs;c->programs=entry;return p;
}
static void script_fault(void *context,uint16_t id,const MessiahScalarRun *report) {
    ScriptServices *c=context;
    fprintf(stderr,"original_world_subroutine_fault id=%u stage=%d command=%zu operation=%zu\n",
        id,report->failure,report->fault_command,report->fault_operation);
    for (ScriptProgram *p=c->programs;p;p=p->next) if (p->id==id && report->failure==1 &&
        report->fault_command<p->program.command_count) {
        const uint8_t *node=p->program.records+32*report->fault_command;
        unsigned left=node[8]|(unsigned)node[9]<<8;float right;memcpy(&right,node+12,4);
        fprintf(stderr,"original_world_subroutine_condition compare=%u flags=%02x left=%u right=%.9g\n",
            node[2],node[10],left,right);
    }
    for (ScriptProgram *p=c->programs;p;p=p->next) if (p->id==id && report->failure==2 &&
        report->fault_operation<p->program.operation_count) {
        size_t offset=p->program.operations[report->fault_operation].offset;
        if (offset<=c->size && c->size-offset>=32) {
            const uint8_t *op=c->data+offset;
            uint32_t call=(uint32_t)op[4]|(uint32_t)op[5]<<8|(uint32_t)op[6]<<16|(uint32_t)op[7]<<24;
            fprintf(stderr,"original_world_subroutine_operation type=%u call=%u offset=%zu\n",op[0],call,offset);
        }
    }
}
static int script_vector(void *context,const uint8_t *op,size_t size,
    const MessiahMutableScalarScope *scope) {
    ScriptServices *c=context;
    if (scope->locals!=c->actor->actor.variables.data || scope->globals!=c->globals->data) return -1;
    return messiah_vector_operation(op,size,&c->actor->actor.variables,c->globals,
        scope->parameters,scope->parameter_count,&c->actor->position);
}
static int script_nearby(void *context,const MessiahScriptNearby *request) {
    ScriptServices *c=context;
    if (messiah_world_actor_count(c->world)!=1) return -1;
    int status=messiah_world_actor_nearby(c->world,c->handle,&c->handle,1,request,1000,1024*1024);
    const MessiahWorldNearby *result=messiah_world_nearby(c->world);
    fprintf(stderr,"world_nearby status=%d flags=%08x offset_known=%u class=%08x type=%u rank=%u; explicit single-actor list\n",
        status,c->actor->actor.state,c->actor->nearby_offset_valid,result->header_class,result->type,result->rank);
    return status;
}
static int script_search(void *context,uint64_t handle,int32_t interval) {
    ScriptServices *c=context;
    if (handle!=c->handle || messiah_world_actor_count(c->world)!=1) return -1;
    size_t order=0;
    int result=messiah_world_actor_search(c->world,handle,&handle,1,&order,1,NULL,0,
        SIZE_MAX,SIZE_MAX,interval,&c->sight,1000,1024*1024);
    fprintf(stderr,"world_ai_search status=%d contacts=%zu interval=%d; actual single-actor diagnostic, no populated game scene\n",
        result,c->actor->ai_contact_count,interval);
    return result;
}
static int script_target_check(void *context,const MessiahScriptTargetCheck *request) {
    ScriptServices *c=context;MessiahAITargetSchedule schedule={0};
    int result=messiah_world_actor_check_target(c->world,c->handle,request,script_search,c,&schedule);
    fprintf(stderr,"world_ai_target_check actor=%" PRIu64 " key=%u interval=%d force=%u status=%d due=%u immediate=%u queued=%zu\n",
        c->handle,request->key,request->interval,request->force,result,schedule.due,schedule.immediate,
        messiah_world_ai(c->world)->queue.count);
    return result;
}
static int script_aim(void *context,int32_t mask,float unused) {
    ScriptServices *c=context;(void)unused;
    if (messiah_world_actor_count(c->world)!=1) return -1;
    int result=messiah_world_actor_aim(c->world,c->handle,0,mask,20);
    fprintf(stderr,"world_aim status=%d mask=%d; explicit single-actor topology, no target\n",result,mask);
    return result;
}
static int script_update_ai(void *context) {
    ScriptServices *c=context;
    /* This probe has one prepared actor, not a claim of full scene population. */
    if (messiah_world_actor_count(c->world)!=1) return -1;
    MessiahWorldAILink link={c->handle,SIZE_MAX,SIZE_MAX};
    int result=messiah_world_actor_update_ai(c->world,c->handle,&link,1,SIZE_MAX,SIZE_MAX,1000,1024*1024);
    fprintf(stderr,"world_ai_update status=%d actor=%" PRIu64 "; explicit single-actor topology, no targets\n",result,c->handle);
    return result;
}
static int script_spawn_action(void *context,uint32_t id) {
    ScriptServices *c=context;const MessiahCmpAction *action=NULL;
    for (size_t i=0;i<c->action_count;++i) if (c->actions[i].id==id) {action=c->actions+i;break;}
    int result=messiah_world_actor_spawn_action(c->world,c->handle,c->data,c->size,id,action,
        c->archive,c->random,c->actor->actor.has_ai?c->actor->actor.ai_class:0,16*1024*1024);
    fprintf(stderr,"world_spawn_action requested=%u status=%d current=%u previous=%u blend=%u\n",
        id,result,c->actor->actor.current_action,c->actor->previous_action,c->actor->playback.blend_left);
    return result;
}
static int script_interact(void *context,int16_t mode,int16_t mask) {
    ScriptServices *c=context;
    if (messiah_world_actor_count(c->world)!=1) return -1;
    MessiahInteractionProbe result;
    int status=messiah_world_actor_interaction_probe(c->world,c->handle,c->handle,
        &c->handle,1,mask,&c->sight,1000000,1024*1024,&result);
    if (status) return status;
    fprintf(stderr,"world_interaction mode=%d mask=%d selected=%zu flags=%08x ready=%u; actual single-actor registry, effects pending\n",
        mode,mask,result.selection.selected,result.collision_flags,result.ready);
    return result.ready?-3:0;
}
static int script_check_triggers(void *context) {
    ScriptServices *c=context;
    if (!(c->camera.valid&MESSIAH_CAMERA_PAIR)) {
        fprintf(stderr,"world_triggers missing initialized script camera pair\n");return -3;
    }
    /* Historical helper names describe offsets, not script Camera operands:
     * trigger distance1b0 is script angle; trigger height1a8 is script distance. */
    c->trigger_pass.camera_distance=c->camera.angle;
    c->trigger_pass.camera_height=c->camera.distance;
    c->trigger_controls.override_active=c->controls.override_enabled;
    MessiahTriggerObjectBindings objects={&c->object_queue,c->trigger_scene_token,
        c->object_handles,c->triggers->mesh_count};
    MessiahTriggerSceneReport report={0};
    int result=messiah_world_actor_check_triggers(c->world,c->handle,c->handle,
        c->trigger_scene_token,c->triggers,&c->trigger_pass,&c->trigger_controls,
        c->trigger_target,&objects,1000000,&report);
    c->camera.angle=c->trigger_pass.camera_distance;c->camera.distance=c->trigger_pass.camera_height;
    fprintf(stderr,"world_triggers status=%d scene=%u visited=%zu hits=%zu stopped=%zu queued=%zu; actual owned set, explicit single-player diagnostic\n",
        result,c->trigger_scene_token,report.visited,report.hits,report.stopped_index,c->object_queue.count);
    return result;
}
static int script_camera_clearance(void *context,float value) {
    ScriptServices *c=context;
    return messiah_camera_ground_clearance(&c->camera,value);
}
static int script_camera_pair(void *context,uint8_t type,float distance,float angle) {
    ScriptServices *c=context;
    return messiah_camera_pair(&c->camera,&c->controls,type,distance,angle);
}
static int script_print(void *context,const MessiahScriptPrint *output) {
    (void)context;
    if (fwrite(output->text,1,output->length,stderr)!=output->length) return -1;
    if (output->has_value && fprintf(stderr,"%6.2f",output->value)<0) return -1;
    return fputc('\n',stderr)==EOF?-1:0;
}
static int script_query(void *context,int16_t id,int32_t mask,int32_t *value) {
    ScriptServices *c=context;
    if (id==59) return messiah_actor_action_query(&c->actor->actor,c->data,c->size,
        c->actions,c->action_count,mask,value);
    fprintf(stderr,"Original world script missing query=%d mask=%d\n",id,mask);
    return -1;
}
static int original_script(MessiahWorldActors *world,uint64_t handle,
    const uint8_t *data,size_t size,const MessiahCmpAction *actions,size_t action_count,
    const MessiahAnimationArchive *archive,MessiahAnimationRandom *random,Scene *scene,uint16_t owner_flags,uint32_t repetitions,int motion_stages) {
    MessiahWorldActor *a=messiah_world_actor_get(world,handle);
    MessiahCmpStats stats;MessiahCmpProgram p={0};MessiahActorVariables globals={0};
    ScriptServices services={0};MessiahCollisionWorkspace workspace[2]={{0}};
    MessiahCollisionScene collision_scene={0};
    int result=-1;
    if (!a || messiah_cmp_scan(data,size,&stats,NULL,NULL) || !stats.programs) goto done;
    int status=messiah_cmp_load_program(data,size,a->actor.definition.program_ordinal,&p);
    if (status && status!=-2) goto done;
    p.command_capacity=p.command_count;p.operation_capacity=p.operation_count;
    p.records=calloc(p.command_count?p.command_count:1,32);
    p.links=calloc(p.command_count?p.command_count:1,sizeof *p.links);
    p.commands=calloc(p.command_count?p.command_count:1,sizeof *p.commands);
    p.operations=calloc(p.operation_count?p.operation_count:1,sizeof *p.operations);
    if (!p.records || !p.links || !p.commands || !p.operations ||
        messiah_cmp_load_program(data,size,a->actor.definition.program_ordinal,&p)) goto done;
    status=messiah_global_variables_from_cmp(data,size,stats.programs-1,&globals);
    if (status && status!=-2) goto done;
    globals.capacity=globals.size;globals.data=malloc(globals.size?globals.size:1);
    if (!globals.data || messiah_global_variables_from_cmp(data,size,stats.programs-1,&globals)) goto done;
    services=(ScriptServices){.world=world,.handle=handle,.archive=archive,.random=random,.globals=&globals,.controls={1,0,0},.actor=a,.data=data,.size=size,
        .actions=actions,.action_count=action_count};
    services.trigger_scene_token=a->scene;services.trigger_pass.camera_trigger=SIZE_MAX;
    /* Explicit diagnostic initial transition/lock0. Unknown target coordinates
     * stay NaN until real nearest-point selection writes them; no view consumes them. */
    for (unsigned i=0;i<3;++i) services.trigger_target[i]=NAN;
    if (messiah_trigger_scene_create(&scene->model,1000000,64*1024*1024,&services.triggers)) goto done;
    size_t meshes=services.triggers->mesh_count;
    services.object_handles=calloc(meshes?meshes:1,sizeof *services.object_handles);
    services.object_queue.entries=calloc(meshes?meshes:1,sizeof *services.object_queue.entries);
    services.object_queue.capacity=meshes;
    if (!services.object_handles || !services.object_queue.entries) goto done;
    for (size_t i=0;i<meshes;++i) services.object_handles[i]=((uint64_t)a->scene<<32)|(i+1);
    size_t n=scene->tree_nodes?scene->tree_nodes:1;
    for (unsigned i=0;i<2;++i) {
        workspace[i].nodes=calloc(n,sizeof *workspace[i].nodes);
        workspace[i].stack=calloc(n,sizeof *workspace[i].stack);
        workspace[i].candidates=calloc(n,sizeof *workspace[i].candidates);
        workspace[i].node_capacity=workspace[i].stack_capacity=workspace[i].candidate_capacity=n;
        if (!workspace[i].nodes || !workspace[i].stack || !workspace[i].candidates) goto done;
    }
    collision_scene=(MessiahCollisionScene){&scene->model,a->scene,owner_flags,1,1};
    services.sight=(MessiahWorldAISight){&collision_scene,1,2,{0,0,0,0,1,n,n,n},&workspace[0],&workspace[1]};
    if (messiah_world_ai(world)->ready && messiah_world_actor_reserve_ai_timers(world,handle,32,4096)) goto done;
    MessiahScriptCalls calls={.context=&services,.max_call_depth=32,
        .check_triggers=script_check_triggers,.interact=script_interact,
        .aim=script_aim,.nearby=script_nearby,.ai_target_check=script_target_check,.ai_update=script_update_ai,.spawn_action=script_spawn_action,.lookup=script_lookup,.fault=script_fault,.vector_operation=script_vector,
        .query=script_query,.print=script_print,.camera_ground_clearance=script_camera_clearance,
        .camera_pair=script_camera_pair};
    for (uint32_t iteration=0;iteration<repetitions;++iteration) {
        MessiahScalarRun report={0};size_t budget=1000000;
        result=messiah_world_actor_run_script(world,handle,data,size,&p,&globals,&calls,&budget,&report);
        int script_status=result;
        if (!result && messiah_world_ai(world)->ready && messiah_world_ai(world)->queue.count) {
            int work_status=messiah_world_ai_work_step(world,&handle,1,1000,script_search,&services);
            fprintf(stderr,"world_ai_queue_step status=%d remaining=%zu; explicit diagnostic dispatch after script\n",
                work_status,messiah_world_ai(world)->queue.count);
            if (work_status<0) result=work_status;
        }
        if (!result && motion_stages) {
            /* Original461879..461891 post-script flags. */
            a->actor.core.flags|=UINT32_C(0x08000000);
            a->actor.core.header_flags&=(uint16_t)~8u;
        }
        if (!result && (motion_stages || repetitions>1 || a->actor.current_action!=a->actor.initial_action)) {
            int pose_status=messiah_world_actor_update_pose(world,handle,16*1024*1024);
            fprintf(stderr,"post_script_action_pose status=%d action=%u nodes=%zu blend_left=%u; explicit diagnostic update after script stop\n",
                pose_status,a->actor.current_action,a->pose_count,a->playback.blend_left);
            if (pose_status) result=pose_status;
        }
        if (!result && motion_stages) {
            /* Explicit composition of verified stages in a static scene.
             * Not scheduler eligibility, full activation or dynamic geometry. */
            float offset[3]={a->feet_offset_xz[0],a->actor.core.feet_offset,a->feet_offset_xz[1]};
            MessiahSceneMoveConfig config={0,0,0,1,1,n,n,n};
            const char *stage="ground";
            result=messiah_world_actor_apply_ground_motion(world,handle,offset,&collision_scene,1,0,2,
                &config,&workspace[0],&workspace[1]);
            if (!result) {
                stage="movement";config.iterations=5;
                result=messiah_world_actor_collide_sphere(world,handle,offset,&collision_scene,1,6,
                    &config,&workspace[0],&workspace[1]);
            }
            if (!result) {stage="contact";result=messiah_world_actor_publish_contact(world,handle);}
            if (!result) {stage="history";result=messiah_world_actor_finish_motion(world,handle);}
            if (!result) {stage="actor-counter";result=messiah_actor_advance_counters(&a->actor);}
            if (!result) {stage="world-counter";result=messiah_world_counter_advance(world);}
            fprintf(stderr,"original_script_motion iteration=%u status=%d stage=%s position=%.9g,%.9g,%.9g active_time=%u world_counter=%u contacts=%u; explicit static-scene composition, no full scheduler\n",
                iteration+1,result,stage,a->position.positions[0][0],a->position.positions[0][1],
                a->position.positions[0][2],a->actor.active_time,messiah_world_game(world)->counter,a->movement.contacts);
        }
        fflush(stdout);
        fprintf(stderr,"original_world_script actor=%" PRIu64 " program=%zu status=%d operations=%zu conditions=%zu stage=%d command=%zu operation=%zu camera_valid=%u; constructor globals and explicit camera controls, no scheduler\n",
            handle,a->actor.definition.program_ordinal,script_status,report.operations,report.conditions,
            report.failure,report.fault_command,report.fault_operation,services.camera.valid);
        fprintf(stderr,"original_script_reentry iteration=%u/%u status=%d action=%u phase=%u active_time=%u; retained locals/globals/AI/camera, explicit script and pose stages, no full tick\n",
            iteration+1,repetitions,result,a->actor.current_action,a->playback.phase,a->actor.active_time);
        if (report.failure==2 && report.fault_operation<p.operation_count) {
            MessiahCmpSpan span=p.operations[report.fault_operation];
            if (span.offset<=size && size-span.offset>=32) {
                const uint8_t *op=data+span.offset;
                uint32_t call=(uint32_t)op[4]|(uint32_t)op[5]<<8|(uint32_t)op[6]<<16|(uint32_t)op[7]<<24;
                fprintf(stderr,"original_world_script_fault type=%u call=%u offset=%zu\n",op[0],call,span.offset);
                if (op[0]==7) {
                    MessiahScalarScope scope={a->actor.variables.data,globals.data,NULL,
                        a->actor.variables.count,globals.count,0};uint32_t id;
                    if (!messiah_script_spawn_action_decode(op,span.length,&scope,&id))
                        fprintf(stderr,"original_world_script_spawn_action requested=%u\n",id);
                }
            }
        }
        if (result) break;
    }
done:
    while (services.programs) {
        ScriptProgram *next=services.programs->next;
        script_program_free(&services.programs->program);free(services.programs);services.programs=next;
    }
    for (unsigned i=0;i<2;++i) {free(workspace[i].nodes);free(workspace[i].stack);free(workspace[i].candidates);}
    free(services.object_handles);free(services.object_queue.entries);
    messiah_trigger_scene_destroy(services.triggers);
    free(globals.data);script_program_free(&p);
    return result;
}

/* Explicit120-stage integration run; eligibility/game-tick order is external. */
static int pose_snapshot(MessiahWorldActors *actors,uint64_t handle) {
    MessiahWorldActor *a=messiah_world_actor_get(actors,handle);
    const MessiahModel *resource=messiah_model_instance_get(a->model_instance)->model;
    const MessiahModelView *model=messiah_model_get(resource);
    size_t bytes=model->node_count*12*sizeof(float);
    float *previous=calloc(1,bytes);int result=-1;unsigned changes=0;
    size_t points=0,triangles=0;uint64_t hash=UINT64_C(14695981039346656037);
    if (!previous) goto done;
    for (unsigned step=0;step<120;++step) {
        if (messiah_world_actor_update_pose(actors,handle,1024*1024)) goto done;
        if (step && memcmp(a->poses,previous,bytes)) ++changes;
        memcpy(previous,a->poses,bytes);
        for (size_t j=0;j<bytes;++j) hash=(hash^((const uint8_t *)a->poses)[j])*UINT64_C(1099511628211);
        MessiahModelMesh *mesh=NULL;
        if (messiah_model_mesh_create(resource,a->poses,a->pose_count,1,16*1024*1024,&mesh)) goto done;
        points=mesh->point_count;triangles=mesh->triangle_count;messiah_model_mesh_destroy(mesh);
    }
    printf("persistent_pose actor=%" PRIu64 " updates=%u phase=%u events=%u changed=%u nodes=%zu points=%zu triangles=%zu hash=%016" PRIx64 "; no movement/scheduler\n",
        handle,a->pose_updates,a->playback.phase,a->animation_events,changes,a->pose_count,points,triangles,hash);
    printf("motion_target actor=%" PRIu64 " position=%.9g,%.9g,%.9g requested=%.9g,%.9g,%.9g; collision pending\n",
        handle,a->position.positions[0][0],a->position.positions[0][1],a->position.positions[0][2],
        a->requested_position[0],a->requested_position[1],a->requested_position[2]);
    result=0;
done:
    free(previous);return result;
}

/* Synthetic query program executes through the VM against live contact data;
 * it is deliberately separate from the unintegrated original actor program. */
static int contact_script(MessiahWorldActors *actors,uint64_t handle) {
    uint8_t data[232]={0},records[32],global_data[32]={0};
    MessiahCommandLinks link;MessiahCmpCommand command;MessiahCmpSpan operations[4];
    MessiahCmpProgram program={records,&link,&command,operations,1,4,0,0,{0,0}};
    int16_t ids[4]={18,44,26,23};data[56]=1;data[75]=255;data[88]=4;
    for (unsigned i=0;i<4;++i) {
        uint8_t *op=data+104+32*i;float id=ids[i];
        op[0]=17;op[1]=0x10;op[8]=(uint8_t)i;op[10]=9;
        memcpy(op+4,&id,4);global_data[8*i+2]=1;
    }
    if (messiah_cmp_load_program(data,sizeof data,0,&program)) return -1;
    MessiahActorVariables globals={global_data,sizeof global_data,4,sizeof global_data};
    size_t budget=100;MessiahScalarRun report;
    if (messiah_world_actor_run_script(actors,handle,data,sizeof data,&program,&globals,NULL,&budget,&report)) return -1;
    for (unsigned i=0;i<4;++i) {
        int32_t expected;float actual;
        if (messiah_world_actor_collision_query(actors,handle,ids[i],-1,&expected)) return -1;
        memcpy(&actual,global_data+8*i+4,4);
        if (actual!=(float)expected) return -1;
    }
    printf("diagnostic_contact_script actor=%" PRIu64 " operations=%zu; synthetic query18/44/26/23 assignments through VM, not original Bob script\n",handle,report.operations);
    return report.operations==4?0:-1;
}

/* Explicit diagnostic registry, NOT original scene activation. */
static int ground_snapshot(MessiahWorldActors *actors,uint64_t handle,Scene *scene,uint16_t owner_flags,int motion) {
    MessiahWorldActor *a=messiah_world_actor_get(actors,handle);
    size_t n=scene->tree_nodes?scene->tree_nodes:1;
    MessiahCollisionWorkspace scratch[2]={{0}};int result=-1;
    for (unsigned i=0;i<2;++i) {
        scratch[i].nodes=calloc(n,sizeof *scratch[i].nodes);
        scratch[i].stack=calloc(n,sizeof *scratch[i].stack);
        scratch[i].candidates=calloc(n,sizeof *scratch[i].candidates);
        scratch[i].node_capacity=scratch[i].stack_capacity=scratch[i].candidate_capacity=n;
        if (!scratch[i].nodes || !scratch[i].stack || !scratch[i].candidates) goto done;
    }
    MessiahCollisionScene entry={&scene->model,a->scene,owner_flags,1,1};
    MessiahSceneMoveConfig config={0,0,0,1,1,n,n,n};
    float offset[3]={0,a->actor.core.feet_offset,0};
    if (motion) {
        /* Explicit resumed snapshot: not a claim about constructor ordering. */
        memcpy(a->previous_orientation,a->orientation,sizeof a->previous_orientation);
        unsigned contacts=0,grounded=0,changed=0,stationary_tail=0,settled_tail=0;float initial_y=a->position.positions[0][1];
        float last_y=initial_y,last_position[3];
        memcpy(last_position,a->position.positions[0],sizeof last_position);
        for (unsigned tick=0;tick<120;++tick) {
            result=messiah_world_actor_update_pose(actors,handle,16*1024*1024);
            if (result) goto motion_error;
            result=messiah_world_actor_apply_ground_motion(actors,handle,offset,&entry,1,0,2,
                &config,&scratch[0],&scratch[1]);
            if (result) goto motion_error;
            MessiahSceneMoveConfig movement=config;movement.iterations=5;
            result=messiah_world_actor_collide_sphere(actors,handle,offset,&entry,1,6,
                &movement,&scratch[0],&scratch[1]);
            if (result) goto motion_error;
            contacts+=a->movement.contacts;grounded+=!!(a->actor.core.flags&0x80000);
            stationary_tail=memcmp(last_position,a->position.positions[0],sizeof last_position)?0:stationary_tail+1;
            memcpy(last_position,a->position.positions[0],sizeof last_position);
            settled_tail=(a->position.positions[0][1]==last_y && a->physical_velocity[1]==0 &&
                (a->actor.core.flags&0x80000))?settled_tail+1:0;
            changed+=a->position.positions[0][1]!=last_y;last_y=a->position.positions[0][1];
            result=messiah_world_actor_publish_contact(actors,handle);
            if (result) goto motion_error;
            result=messiah_world_actor_finish_motion(actors,handle);
            if (result) goto motion_error;
            if (tick<20 || tick>=115)
                printf("diagnostic_motion_step tick=%u y=%.9g velocity_y=%.9g ground_contacts=%u move_contacts=%u flags=%08x x=%.9g z=%.9g root_dx=%.9g root_dz=%.9g vx=%.9g vz=%.9g\n",
                    tick+1,last_y,a->physical_velocity[1],a->ground_movement.contacts,a->movement.contacts,a->actor.core.flags,a->position.positions[0][0],a->position.positions[0][2],a->pose.delta[0],a->pose.delta[2],a->physical_velocity[0],a->physical_velocity[2]);
        }
        printf("diagnostic_motion actor=%" PRIu64 " steps=120 initial_y=%.9g final_y=%.9g changed=%u contacts=%u grounded=%u stationary_tail=%u settled_tail=%u velocity_y=%.9g; explicit static-scene stages, no scheduler/platform/script proof\n",
            handle,initial_y,last_y,changed,contacts,grounded,stationary_tail,settled_tail,a->physical_velocity[1]);
        int32_t angle,face,material;
        if (messiah_world_actor_collision_query(actors,handle,18,-1,&angle) ||
            messiah_world_actor_collision_query(actors,handle,44,-1,&face) ||
            messiah_world_actor_collision_query(actors,handle,26,-1,&material)) {
            result=-1;goto motion_error;
        }
        printf("diagnostic_contact actor=%" PRIu64 " angle=%d face=%d material=%08x normal=%.9g,%.9g,%.9g; native query18/44/26, no script execution\n",
            handle,angle,face,(unsigned)material,a->contact.normal[0],a->contact.normal[1],a->contact.normal[2]);
        result=contact_script(actors,handle);
        if (result) goto motion_error;
        result=0;goto done;
motion_error:
        fprintf(stderr,"Diagnostic motion failed status=%d\n",result);goto done;
    }
    result=messiah_world_actor_apply_ground_motion(actors,handle,offset,&entry,1,0,2,
        &config,&scratch[0],&scratch[1]);
    printf("diagnostic_ground actor=%" PRIu64 " status=%d type=%u action_flags=%u sphere_contacts=%u ray_used=%u ray_contacts=%u distance=%d target_y=%.9g velocity_y=%.9g; selected scene enabled only in diagnostic registry, no game activation\n",
        handle,result,a->actor.core.type,a->action_record[3],a->ground_movement.contacts,
        a->ground_ray_used,a->ground_ray.contacts,a->ground_distance,a->requested_position[1],a->physical_velocity[1]);
done:
    for (unsigned i=0;i<2;++i) {free(scratch[i].nodes);free(scratch[i].stack);free(scratch[i].candidates);}
    return result;
}
/* Bounded camera integration on real startup geometry and a real CMP actor.
 * Camera controls are explicit diagnostic inputs, not recovered startup defaults. */
static int camera_frames(MessiahWorldActors *world,uint64_t actor,Scene *scenes,
    const MessiahScnInitial *states,size_t count,unsigned frames,float distance,float height) {
    MessiahCollisionScene *registry=calloc(count?count:1,sizeof *registry);
    uint16_t *rollback=calloc(count?count:1,sizeof *rollback);
    MessiahCollisionWorkspace scratch[2]={{0}};int rc=-1;size_t n=1;
    if (!registry || !rollback || !actor) goto done;
    for (size_t i=0;i<count;++i) {
        registry[i]=(MessiahCollisionScene){scenes[i].bytes?&scenes[i].model:NULL,(uint32_t)i+1,
            states[i].entry.owner_flags,scenes[i].bytes!=NULL,scenes[i].bytes!=NULL};
        if (scenes[i].tree_nodes>n) n=scenes[i].tree_nodes;
        if (scenes[i].bytes) {
            size_t added=0;
            if (messiah_world_scene_objects_register(world,(uint32_t)i+1,scenes[i].object_states,
                scenes[i].model.mesh_count,(size_t)scenes[i].model.mesh_count*129,&added)) goto done;
            printf("registered_scene_objects scene=%zu meshes=%u inserted=%zu; serialized initial flags/order\n",
                i+1,scenes[i].model.mesh_count,added);
        }
    }
    fprintf(stderr,"Camera diagnostic uses enabled=loaded=1 ONLY for prepared geometry; original scene activation/restore is not executed\n");
    if (n>1000000 || count>10000) goto done;
    for (unsigned i=0;i<2;++i) {
        scratch[i].nodes=calloc(n,sizeof *scratch[i].nodes);
        scratch[i].stack=calloc(n,sizeof *scratch[i].stack);
        scratch[i].candidates=calloc(n,sizeof *scratch[i].candidates);
        scratch[i].node_capacity=scratch[i].stack_capacity=scratch[i].candidate_capacity=n;
        if (!scratch[i].nodes || !scratch[i].stack || !scratch[i].candidates) goto done;
    }
    MessiahWorldActor *a=messiah_world_actor_get(world,actor);
    if (!a || messiah_world_player_select(world,actor,count*2)) goto done;
    MessiahWorldCamera initial={0};
    if (messiah_camera_pair(&initial.update.properties,&initial.script_controls,15,distance,height) ||
        messiah_camera_pair(&initial.update.properties,&initial.script_controls,16,0,0)) goto done;
    initial.script_controls.interpolate=1;initial.update.property_speed=1;
    memcpy(initial.update.motion.position,a->position.positions[0],12);
    memcpy(initial.update.motion.target,a->position.positions[0],12);
    initial.update.motion.target[2]+=1;
    if (messiah_world_camera_restore(world,&initial)) goto done;
    const float up[3]={0,1,0};
    MessiahWorldCameraFrame frame={.source={.mode=-1},.up=up,.actor_budget=count*2,
        .rollback_flags=rollback,.rollback_capacity=count};
    MessiahSceneMoveConfig config={.kind=0,.iterations=1,.node_budget=1000000,
        .object_budget=1000000,.face_budget=1000000};
    size_t scene_budget=count*(count+1)/2+count;
    unsigned contact_frames=0;uint32_t checksum=2166136261u;
    for (unsigned i=0;i<frames;++i) {
        uint32_t flags=0;uint8_t snapped=0;
        rc=messiah_world_camera_frame(world,actor,registry,count,scene_budget,&config,
            &scratch[0],&scratch[1],&frame,&flags,&snapped);
        if (rc) {fprintf(stderr,"camera_frame failure frame=%u status=%d\n",i,rc);goto done;}
        const MessiahWorldCamera *camera=messiah_world_camera(world);
        if (!camera->view_known) {rc=-1;goto done;}
        for (unsigned j=0;j<12;++j) if (!isfinite(camera->view[j])) {rc=-1;goto done;}
        const uint8_t *bytes=(const uint8_t *)camera->view;
        for (size_t j=0;j<sizeof camera->view;++j) checksum=(checksum^bytes[j])*16777619u;
        contact_frames+=flags!=0;
        if (!i || i+1==frames) printf("camera_frame=%u actor=%" PRIu64 " scene=%u position=%.9g,%.9g,%.9g target=%.9g,%.9g,%.9g flags=%08x snapped=%u\n",
            i,actor,a->scene,camera->update.motion.position[0],camera->update.motion.position[1],camera->update.motion.position[2],
            camera->update.motion.target[0],camera->update.motion.target[1],camera->update.motion.target[2],flags,snapped);
    }
    printf("PASS camera frames=%u contact_frames=%u view_checksum=%08x distance=%g height=%g; explicit mode=-1 target_pair=0,0 up=0,1,0 interpolation=1 speed=1; static actors/initial scene poses, no gameplay/input/rendering\n",
        frames,contact_frames,checksum,distance,height);rc=0;
done:
    for (unsigned i=0;i<2;++i) {free(scratch[i].nodes);free(scratch[i].stack);free(scratch[i].candidates);}
    free(registry);free(rollback);return rc;
}

int main(int argc,char **argv) {
    int camera_probe=argc==11 && !strcmp(argv[7],"--camera-probe");
    unsigned camera_count=0;float camera_distance=0,camera_height=0;
    if (camera_probe) {
        char *end;unsigned long value=strtoul(argv[8],&end,10);
        if (!*argv[8] || *end || !value || value>10000) return 2;
        camera_count=(unsigned)value;
        camera_distance=strtof(argv[9],&end);if (!*argv[9] || *end || !isfinite(camera_distance)) return 2;
        camera_height=strtof(argv[10],&end);if (!*argv[10] || *end || !isfinite(camera_height)) return 2;
    }
    if ((!camera_probe && argc!=3 && argc!=7 && argc!=12 && argc!=13 && argc!=14 && argc!=15 && argc!=16 && argc!=17 && argc!=18) || (argc>=13 && strcmp(argv[12],"--ground-probe") && strcmp(argv[12],"--motion-probe") && strcmp(argv[12],"--script-probe") && strcmp(argv[12],"--script-motion-probe"))) {fprintf(stderr,"Usage: %s level.scn 3dx-directory [Messiah.cmp ACTOR_ID model.dcr cache.000max [anim.idx anim.dta seed0 seed1 seed2 [--ground-probe|--motion-probe|--script-probe|--script-motion-probe [counter [ai-seed [script-flags [level-index [script-repetitions]]]]]]]]\n",argv[0]);fprintf(stderr,"Camera mode: %s level.scn 3dx-directory Messiah.cmp ACTOR_ID model.dcr cache.000max --camera-probe FRAMES DISTANCE HEIGHT\n",argv[0]);return 2;}
    if (argc>=13 && !strcmp(argv[12],"--script-motion-probe") && argc!=18) {
        fprintf(stderr,"--script-motion-probe requires counter, ai-seed, script-flags, level-index and repetitions snapshots\n");return 2;
    }
    uint32_t counter_snapshot=0,ai_seed=0,script_flags=0,level_index=0,repetitions=1;
    if (argc>=14) {
        if (strcmp(argv[12],"--script-probe") && strcmp(argv[12],"--script-motion-probe")) return 2;
        for (int i=13;i<argc;++i) {
            const char *text=argv[i];if (!*text) return 2;
            for (const char *p=text;*p;++p) if (*p<'0' || *p>'9') return 2;
            char *end;unsigned long long value=strtoull(text,&end,10);
            if (*end || value>UINT32_MAX) return 2;
            if (i==13) counter_snapshot=(uint32_t)value;else if (i==14) ai_seed=(uint32_t)value;else if (i==15) script_flags=(uint32_t)value;else if (i==16) level_index=(uint32_t)value;else {
                if (!value || value>10000) return 2;
                repetitions=(uint32_t)value;
            }
        }
    }
    int32_t actor_id=0;
    if (argc>=7) {
        char *end;long id=strtol(argv[4],&end,10);
        if (!*argv[4] || *end || id<INT16_MIN || id>INT16_MAX) return 2;
        actor_id=(int32_t)id;
    }
    uint8_t *cmp=NULL,*dcr=NULL,*cache=NULL;size_t cmp_size=0,dcr_size=0,cache_size=0;
    MessiahModel *actor_model=NULL;MessiahWorldActors *actors=NULL;
    uint8_t *animation_index=NULL,*animation_data=NULL;size_t index_size=0,animation_size=0,action_count=0;
    MessiahAnimationArchive archive={0};MessiahAnimationRandom random={{0,0,0}};
    MessiahCmpAction *actions=NULL;
    if (argc>=12) for (unsigned i=0;i<3;++i) {
        char *end;unsigned long n=strtoul(argv[9+i],&end,10);
        if (!*argv[9+i] || *end || n>UINT32_MAX) return 2;
        random.words[i]=(uint32_t)n;
    }
    size_t size=0,prepared=0,spawns=0;int result=1;uint64_t camera_actor=0;
    uint8_t *data=read_blob(argv[1],&size);MessiahScn view={0};Scene *scenes=NULL;MessiahScnInitial *states=NULL;
    if (!data || messiah_scn_open(data,size,&view)) {
        fprintf(stderr,"SCN invalid or unreadable: %s\n",argv[1]);goto done;
    }
    scenes=calloc(view.count?view.count:1,sizeof(*scenes));if (!scenes) goto done;
    states=calloc(view.count?view.count:1,sizeof(*states));if (!states) goto done;
    for (size_t i=0;i<view.count;++i)
        if (messiah_scn_initial(&view,i,SIZE_MAX,states+i)) goto done;
    if (argc>=7) {
        MessiahActorModelSpec spec;
        cmp=read_blob(argv[3],&cmp_size);dcr=read_blob(argv[5],&dcr_size);cache=read_blob(argv[6],&cache_size);
        if (!cmp || !dcr || !cache || messiah_actor_model_spec(cmp,cmp_size,actor_id,&spec)) goto done;
        size_t n=spec.model_path.length,hostlen=strlen(argv[5]);
        if (n>hostlen) goto done;
        for (size_t j=0;j<n;++j) {
            unsigned char a=cmp[spec.model_path.offset+j],b=(unsigned char)argv[5][hostlen-n+j];
            if (a=='\\') a='/';
            if (b=='\\') b='/';
            if (tolower(a)!=tolower(b)) goto done;
        }
        if (messiah_model_create_cached(dcr,dcr_size,cache,cache_size,spec.resource_scale,8,0x40,spec.material_flags,1000000,&actor_model) ||
            messiah_world_actors_create(view.count?view.count:1,16*1024*1024,&actors)) goto done;
    }
    if (argc>=14) {
        const uint8_t keys[256]={0};
        if (messiah_world_keyboard_prepare(actors,keys,-1) || messiah_world_keyboard_step(actors,keys)) goto done;
        fprintf(stderr,"Explicit released keyboard snapshot; no OS/controller polling\n");
        const uint32_t cheats[3]={0};
        if (argc>=16) {
            if (messiah_world_script_flags_set(actors,script_flags)) goto done;
            fprintf(stderr,"Explicit script flags4fdb18=%08x; snapshot supplied by CLI, no inferred level/save state\n",script_flags);
        }
        if (messiah_world_cheat_keys_set(actors,0)) goto done;
        fprintf(stderr,"Explicit cheat-key mode=0; no debug-key toggle processing\n");
        if (messiah_world_cheats_set(actors,cheats)) goto done;
        fprintf(stderr,"Explicit empty cheat-code snapshot; no keyboard sequence processing\n");
        if (messiah_world_counter_set(actors,counter_snapshot)) goto done;
        fprintf(stderr,"Explicit shared world counter=%u; no automatic clock advancement\n",counter_snapshot);
    }
    if (argc>=17) {
        if (messiah_world_level_index_set(actors,level_index)) goto done;
        fprintf(stderr,"Explicit level index4fdb1c=%08x; independent CLI snapshot\n",level_index);
    }
    if (argc>=15) {
        if (messiah_world_ai_prepare(actors,view.count?view.count:1,ai_seed,1024*1024)) goto done;
        fprintf(stderr,"Explicit world AI CRT seed=%u; separate from animation RNG\n",ai_seed);
    }
    if (argc>=12) {
        animation_index=read_blob(argv[7],&index_size);animation_data=read_blob(argv[8],&animation_size);
        if (!animation_index || !animation_data || messiah_animation_archive_open(&archive,
            animation_index,index_size,animation_data,animation_size)) goto done;
        int rc=messiah_cmp_actions(cmp,cmp_size,NULL,0,&action_count);
        if ((rc && rc!=-2) || action_count>1000000) goto done;
        actions=calloc(action_count?action_count:1,sizeof(*actions));
        if (!actions || messiah_cmp_actions(cmp,cmp_size,actions,action_count,&action_count)) goto done;
    }
    MessiahScnRegistry registry={states,view.count,view.count?0:SIZE_MAX,view.count};
    for (size_t i=0;i<view.count;++i) {
        Scene *s=scenes+i;MessiahScnInitial *state=states+i;
        uint32_t token=0;
        if (messiah_scn_lookup(&registry,(const uint8_t *)state->entry.filename,
            strlen(state->entry.filename),&token) || token!=i+1) {
            fprintf(stderr,"Scene registry self-lookup failed: %s\n",state->entry.filename);goto done;
        }
        s->path=resolve(argv[2],state->entry.filename);
        if (!s->path) {fprintf(stderr,"Missing or ambiguous model: %s\n",state->entry.filename);goto done;}
        if (!state->entry.initial_load && !state->entry.initial_spawn) continue;
        if (prepare(s)) {fprintf(stderr,"Startup geometry invalid: %s\n",s->path);goto done;}
        ++prepared;
        printf("scene=%zu id=%u owner_flags=%u model=%s initial_load=%u initial_spawn=%u meshes=%u textures=%u tree_nodes=%zu enabled=%u loaded=%u\n",
            i,state->entry.id,state->entry.owner_flags,state->entry.filename,
            state->entry.initial_load,state->entry.initial_spawn,s->model.mesh_count,
            s->model.texture_count,s->tree_nodes,state->entry.enabled,state->loaded);
        if (state->entry.initial_spawn) {
            float point[3];int status=messiah_3dx_spawn_point(s->model.data,s->model.size,point);
            if (status<0) {fprintf(stderr,"Invalid spawn metadata: %s\n",s->path);goto done;}
            if (!status) {
                ++spawns;printf("spawn_scene=%zu position=%.9g,%.9g,%.9g\n",i,point[0],point[1],point[2]);
                if (actors) {
                    uint64_t handle;
                    if (messiah_world_actor_spawn(actors,cmp,cmp_size,actor_id,actor_model,0,
                        (uint32_t)i+1,(uint32_t)spawns-1,point,4*1024*1024,&handle)) goto done;
                    if (!camera_actor) camera_actor=handle;
                    MessiahWorldActor *a=messiah_world_actor_get(actors,handle);
                    if (argc>=12) {
                        const MessiahCmpAction *action=NULL;
                        for (size_t k=0;k<action_count;++k) if (actions[k].id==a->actor.current_action) {action=actions+k;break;}
                        if (!action || messiah_world_actor_prepare_animation(actors,handle,cmp,cmp_size,action,
                            &archive,&random,a->actor.has_ai?a->actor.ai_class:0,4*1024*1024)) goto done;
                        const MessiahActionAnimationGroup *g=a->animations.groups+a->selected_group;
                        printf("prepared_animation actor=%" PRIu64 " action=%u group=%zu parts=%zu rows=%u samples=%u scale=%g speed=%u\n",
                            handle,a->actor.current_action,a->selected_group,g->part_count,g->sequence.track_count,
                            g->sequence.sample_count,a->animation_scale,g->speed);
                        if (pose_snapshot(actors,handle)) goto done;
                        if (argc>=13 && ground_snapshot(actors,handle,s,state->entry.owner_flags,strcmp(argv[12],"--ground-probe")!=0)) goto done;
                        if (argc>=13 && (!strcmp(argv[12],"--script-probe") || !strcmp(argv[12],"--script-motion-probe")) &&
                            original_script(actors,handle,cmp,cmp_size,actions,action_count,&archive,&random,s,state->entry.owner_flags,repetitions,!strcmp(argv[12],"--script-motion-probe"))) goto done;
                    }
                    printf("prepared_actor=%" PRIu64 " id=%d scene=%u serial=%u ai=%u locals=%zu position=%.9g,%.9g,%.9g\n",
                        handle,actor_id,a->scene,a->serial,a->ai.valid,a->actor.variables.count,
                        a->position.positions[0][0],a->position.positions[0][1],a->position.positions[0][2]);
                }
            }
            else printf("spawn_scene=%zu position=absent\n",i);
        }
    }
    printf("PASS resource preflight: scenes=%u resolved=%u prepared=%zu spawn_points=%zu\n",
        view.count,view.count,prepared,spawns);
    printf("Owned prepared actors=%zu. Resources retained together until exit; scene postprocessing, actor activation and scheduler remain pending.\n",messiah_world_actor_count(actors));
    if (camera_probe && camera_frames(actors,camera_actor,scenes,states,view.count,
        camera_count,camera_distance,camera_height)) goto done;
    result=0;
done:
    messiah_world_actors_destroy(actors);messiah_model_destroy(actor_model);
    free(actions);free(animation_index);free(animation_data);
    free(cmp);free(dcr);free(cache);
    if (scenes) for (size_t i=0;i<view.count;++i) {
        free(scenes[i].object_states);free(scenes[i].textures);free(scenes[i].meshes);free(scenes[i].bytes);free(scenes[i].path);
    }
    free(states);free(scenes);free(data);return result;
}
