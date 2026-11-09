/* Host-only bounded scalar script probe. Does not launch the original engine. */
#include "messiah_runtime.h"
#include "messiah_actor.h"
#include "messiah_camera.h"
#include "messiah_game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

typedef struct CachedProgram {
    uint16_t id; MessiahCmpProgram program; struct CachedProgram *next;
} CachedProgram;
typedef struct { const uint8_t *data; size_t size; CachedProgram *head; MessiahActorInstance *actor; MessiahCmpAction *actions; size_t action_count; MessiahCameraState *camera; MessiahCameraControls *camera_controls; MessiahGameState *game; } ProgramCache;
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
    if (cache->game && !messiah_game_query(cache->game,id,mask,value)) return 0;
    if (cache->actor && id==59 && !messiah_actor_action_query(cache->actor,cache->data,
        cache->size,cache->actions,cache->action_count,mask,value)) return 0;
    if (cache->actor && !messiah_actor_query(cache->actor,id,mask,value)) return 0;
    fprintf(stderr,"Engine query unavailable: id=%d mask=%d (service not initialized or implemented)\n",(int)id,(int)mask);
    return -1;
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
static uint8_t *scope_copy(const uint8_t *data,const MessiahCmpProgramInfo *info) {
    size_t bytes=(size_t)info->variable_count*8;
    uint8_t *copy=malloc(bytes?bytes:1);
    if (copy) memcpy(copy,data+info->variable_offset,bytes);
    return copy;
}
int main(int argc,char **argv) {
    size_t ordinal,invocations=1;
    int actor_mode=(argc==5 || argc==6) && !strcmp(argv[2],"--actor");
    int has_counter=actor_mode && argc==6;size_t counter_snapshot=0;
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
        fprintf(stderr,"Usage: %s Messiah.cmp program-ordinal [invocations:1..100000] OR Messiah.cmp --actor signed-id invocations [game-counter-snapshot:u32]\n",argv[0]); return 2;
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
    MessiahGameState game={0};
    if (has_counter) {
        messiah_game_counter_set(&game,(uint32_t)counter_snapshot);
        fprintf(stderr,"Explicit game-counter snapshot=%u (no scheduler advancement)\n",game.counter);
    }
    MessiahCameraState camera={0};
    MessiahCameraControls camera_controls={1,0,0}; /* Explicit probe policy; no frame/input controller yet. */
    ProgramCache cache={.data=data,.size=size}; MessiahScriptCalls calls={lookup,&cache,32,call_fault,unavailable_query,script_print,0,actor_flag,direction,state,camera_clearance,camera_pair,NULL};
    MessiahCmpStats stats; MessiahCmpProgram program={0}; MessiahCmpProgramInfo info,global;
    MessiahActorInstance actor={0};
    if (actor_mode) {
        int status=messiah_actor_instance_init(data,size,actor_id,&actor);
        if (status!=0 && status!=-2) { fprintf(stderr,"Actor initialization failed id=%d\n",(int)actor_id);goto done; }
        locals=malloc(actor.variables.size?actor.variables.size:1);
        if (!locals) goto done;
        actor.variables.data=locals;actor.variables.capacity=actor.variables.size;
        if (messiah_actor_instance_init(data,size,actor_id,&actor)) goto done;
        ordinal=actor.definition.program_ordinal;
        cache.actor=&actor;cache.game=&game;cache.camera=&camera;cache.camera_controls=&camera_controls;
        int indexed=messiah_cmp_actions(data,size,NULL,0,&cache.action_count);
        if (indexed!=0 && indexed!=-2) goto done;
        if (cache.action_count>SIZE_MAX/sizeof(*cache.actions)) goto done;
        cache.actions=malloc(cache.action_count*sizeof(*cache.actions)+1);
        if (!cache.actions || messiah_cmp_actions(data,size,cache.actions,cache.action_count,&cache.action_count)) goto done;
        /* Reject missing initial actions before exposing constructor snapshots. */
        int found=!actor.current_action;
        for (size_t i=0;i<cache.action_count;++i) if (cache.actions[i].id==actor.current_action) found=1;
        if (!found) { fprintf(stderr,"Initial action missing: %u\n",actor.current_action);goto done; }
        fprintf(stderr,"Action state: current=%u AI=%u class=0x%08x\n",actor.current_action,actor.has_ai,actor.ai_class);
        fprintf(stderr,"Actor id=%d program=%zu state=%u action=%u rank=%u locals=%zu body_radius=%u health=%d\n",
            actor_id,ordinal,actor.state,actor.initial_action,actor.rank,actor.variables.count,actor.core.body_radius,actor.core.health);
    }
    if (messiah_cmp_scan(data,size,&stats,NULL,NULL) ||
        messiah_cmp_program_info(data,size,ordinal,&info) || info.owner_kind!=5 ||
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
    if (!actor_mode) locals=scope_copy(data,&info);
    globals=scope_copy(data,&global);
    if (!program.records || !program.links || !program.commands || !program.operations || !locals || !globals ||
        messiah_cmp_load_program(data,size,ordinal,&program)) goto done;
    MessiahMutableScalarScope scope={locals,globals,NULL,info.variable_count,global.variable_count,0};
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
                    fprintf(stderr,"Operation type=%u flags=%u subcode=%u serialized_offset=%zu\n",
                        data[span.offset],data[span.offset+1],data[span.offset+10]|(unsigned)data[span.offset+11]<<8,span.offset);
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
    free(cache.actions); free(locals); free(globals); free(data); return result;
}
